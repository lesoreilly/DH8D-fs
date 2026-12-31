(function () {
  'use strict';
  const ROOT = '/Pages/VCockpit/Instruments/DH8D_COVERS/', PIECE = 24576, A = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
  let bus = null, queue = [], started = false, fac = null, facUp = false;
  const text = s => { const i = s.indexOf('\0'); return i < 0 ? s : s.slice(0, i); };
  function b64(u, a, e) {
    const o = [];
    for (let i = a; i < e; i += 3) {
      const l = e - i, v = (u[i] << 16) | ((l > 1 ? u[i + 1] : 0) << 8) | (l > 2 ? u[i + 2] : 0);
      o.push(A[v >> 18], A[(v >> 12) & 63], l > 1 ? A[(v >> 6) & 63] : '=', l > 2 ? A[v & 63] : '=');
    }
    return o.join('');
  }
  const ready = () => bus.callWasm('DH8D_COV_DATA', '0 0 0 ');
  function report(tok, icao) {
    const none = () => bus.callWasm('DH8D_COV_DATA', tok + ' 0 -1 ');
    const ask = () => Coherent.call('GET_METAR_BY_IDENT', icao).then(r => {
      const s = String(r && r.metarString || '').replace(/[^\x20-\x7e]+/g, ' ').trim().slice(0, 900);
      if (!s) { none(); return; }
      const u = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) u[i] = s.charCodeAt(i);
      queue.push([tok, 0, u]);
    }).catch(none);
    try { if (facUp) ask(); else fac = RegisterViewListener('JS_LISTENER_FACILITY', () => { if (!facUp) { facUp = true; ask(); } }); } catch (e) { none(); }
  }
  function get(msg) {
    if (/^0 /.test(String(msg))) { ready(); return; }
    const w = /^(\d+) wx\/([A-Z0-9]{3,4})$/.exec(text(String(msg))); if (w) { report(w[1], w[2]); return; }
    const m = /^(\d+) (\d{3}\/[a-z]+\d?\.(?:json|png))$/.exec(text(String(msg))); if (!m) return;
    const x = new XMLHttpRequest(), none = () => bus.callWasm('DH8D_COV_DATA', m[1] + ' 0 -1 ');
    x.open('GET', ROOT + m[2]); x.responseType = 'arraybuffer';
    x.onload = () => {
      if (x.status !== 200 && x.status !== 0 || !x.response || !x.response.byteLength) { none(); return; }
      const u = new Uint8Array(x.response);
      for (let a = 0; a < u.length; a += PIECE) queue.push([m[1], a, u]);
    };
    x.onerror = none; x.send();
  }
  function tick() {
    for (let k = 0; k < 4 && queue.length; k++) {
      const q = queue.shift();
      bus.callWasm('DH8D_COV_DATA', q[0] + ' ' + q[1] + ' ' + q[2].length + ' ' + b64(q[2], q[1], Math.min(q[1] + PIECE, q[2].length)));
    }
  }
  const COL = { b: 'green', c: 'cyan', d: 'white', e: 'yellow', f: 'magenta', g: 'yellow', h: 'red', i: 'disabled', j: 'yellow', k: 'disabled', l: 'yellow', m: 'yellow', n: 'yellow', o: 'disabled', p: 'blue' };
  const KEY = {
    L1: 'lsk_l1', L2: 'lsk_l2', L3: 'lsk_l3', L4: 'lsk_l4', L5: 'lsk_l5',
    R1: 'lsk_r1', R2: 'lsk_r2', R3: 'lsk_r3', R4: 'lsk_r4', R5: 'lsk_r5',
    DATA: 'data', NAV: 'nav', VNAV: 'vnav', DTO: 'dto', LIST: 'list', PREV: 'prev',
    FUEL: 'fuel', FPL: 'fpl', PERF: 'perf', TUNE: 'tune', MENU: 'menu', NEXT: 'next',
    BACK: 'back', CLR: 'back', MSG: 'msg', ENTER: 'enter',
    PLUSMINUS: 'plus_minus', PLUS: 'plus_minus', MINUS: 'minus',
    DOT: 'dot', SLASH: 'slash', DIV: 'slash',
    PWR: 'pwr_dim', DIM: 'pwr_dim'
  };
  let sock = null, sockWait = 0, lastSent = ['', ''], pending = 0, aircraft = 'DH8D';
  let cfgOn = true, cfgIp = '127.0.0.1', cfgPort = 8088, cfgKey = '1 127.0.0.1 8088';
  function mapKey(name) {
    const k = String(name || '');
    if (KEY[k]) return KEY[k];
    if (/^[A-Z]$/.test(k)) return 'key_' + k;
    if (/^[0-9]$/.test(k)) return 'key_' + k;
    return '';
  }
  function cellOf(body, at) {
    let ch = body.charAt(at) || ' ';
    if (ch === '{') ch = '\u2190';
    else if (ch === '}') ch = '\u2192';
    else if (ch === '~') ch = ' ';
    const col = body.charAt(at + 1) || 'b';
    const flags = (body.charCodeAt(at + 2) || 48) - 48;
    let styles = COL[col] || 'green';
    if (flags & 1) styles += ' r-white';
    if (flags & 2) styles += ' s-text';
    return { content: ch, styles: styles, raw: body.charAt(at) || ' ' };
  }
  function paintCells(body, overlay) {
    const lines = [];
    const stride = 11 * 24 * 3;
    for (let r = 0; r < 11; r++) {
      const cols = [];
      for (let c = 0; c < 24; c++) {
        const at = (r * 24 + c) * 3;
        let cell = cellOf(body, at);
        if (overlay && body.length >= stride * 2) {
          const over = cellOf(body, stride + at);
          if (over.raw !== ' ' && over.raw !== '~' && over.raw !== '\0') cell = over;
        }
        cols.push({ content: cell.content, styles: cell.styles });
      }
      lines.push({ rowStyle: 'fmc-row d-text', cols: cols });
    }
    return lines;
  }
  function screenOf(raw) {
    const textRaw = text(String(raw || ''));
    const nl = textRaw.indexOf('\n');
    if (nl < 0) return null;
    const unit = textRaw.slice(0, nl) === '2' ? 2 : 1;
    const rest = textRaw.slice(nl + 1);
    const split = rest.indexOf('\n');
    if (split < 0) return null;
    const head = rest.slice(0, split).split('|');
    const body = rest.slice(split + 1);
    const flags = head[7] || '0000';
    const on = flags.charAt(0) === '1';
    const overlay = flags.charAt(2) === '1';
    return {
      unit: unit,
      screen: {
        lines: paintCells(body, overlay),
        scratchpad: head[4] || '',
        message: head[5] || '',
        title: head[6] || head[0] || '',
        power: on,
        exec: false
      }
    };
  }
  function sendRaw(message) {
    if (sock && sock.readyState === 1) sock.send(message);
  }
  function publish(raw) {
    const parsed = screenOf(raw);
    if (!parsed) return;
    if (lastSent[parsed.unit - 1] === String(raw)) return;
    lastSent[parsed.unit - 1] = String(raw);
    const json = { aircraft: aircraft };
    json[parsed.unit === 2 ? 'right' : 'left'] = parsed.screen;
    sendRaw('update:wt737/dh8d:' + JSON.stringify(json));
  }
  function ask(unit) {
    if (!bus) return;
    pending = unit;
    bus.callWasm('DH8D_CDU_GET', String(unit));
  }
  function onState(msg) { publish(msg); }
  function dropSock() {
    if (!sock) return;
    const old = sock;
    sock = null;
    try { old.close(); } catch (e) { /* ignore */ }
  }
  function onCfg(msg) {
    const t = text(String(msg || '')).trim().split(/\s+/);
    const on = t[0] === '1';
    const ip = t[1] || '127.0.0.1';
    const port = parseInt(t[2], 10);
    if (!/^\d{1,3}(\.\d{1,3}){3}$/.test(ip) || !Number.isFinite(port) || port < 1 || port > 65535) return;
    const key = (on ? '1' : '0') + ' ' + ip + ' ' + port;
    if (key === cfgKey) return;
    cfgKey = key;
    cfgOn = on;
    cfgIp = ip;
    cfgPort = port;
    dropSock();
    sockWait = 0;
  }
  function askCfg() {
    if (bus) bus.callWasm('DH8D_CDU_CFG', '0');
  }
  function maintain() {
    const now = Date.now();
    if (!cfgOn) { dropSock(); return; }
    if (sock && sock.readyState === 0) {
      if (now - sockWait < 8000) return;
      try { sock.close(); } catch (e) { /* ignore */ }
      sock = null;
      sockWait = now + 30000;
      return;
    }
    if (sock && sock.readyState !== 3) return;
    if (sockWait && now < sockWait) return;
    sockWait = now;
    let next;
    try { next = new WebSocket('ws://' + cfgIp + ':' + cfgPort); } catch (e) { sock = null; sockWait = now + 30000; return; }
    sock = next;
    next.onopen = function () {
      sockWait = 0;
      lastSent[0] = '';
      lastSent[1] = '';
      sendRaw('mcduConnected');
      ask(1); ask(2);
    };
    next.onclose = function () {
      if (sock === next) sock = null;
      sockWait = Date.now() + 30000;
    };
    next.addEventListener('message', function (event) {
      const msg = String(event.data || '');
      if (msg === 'requestUpdate') {
        lastSent[0] = '';
        lastSent[1] = '';
        ask(1);
        ask(2);
        return;
      }
      const m = /^event:wt737\/dh8d:([12]):(.+)$/.exec(msg);
      if (!m || !bus) return;
      const mapped = mapKey(m[2]);
      if (mapped) bus.callWasm('DH8D_CDU_KEY', m[1] + ' ' + mapped);
    });
  }
  function start() {
    if (started || typeof RegisterCommBusListener !== 'function') return;
    started = true;
    bus = RegisterCommBusListener(ready);
    bus.on('DH8D_COV_GET', get);
    bus.on('DH8D_CDU_STATE', onState);
    bus.on('DH8D_CDU_CFG_STATE', onCfg);
    setInterval(tick, 30);
    try { aircraft = String(SimVar.GetSimVarValue('TITLE', 'string') || SimVar.GetSimVarValue('ATC MODEL', 'string') || 'DH8D'); } catch (e) { /* keep DH8D */ }
    askCfg();
    setInterval(function () {
      askCfg();
      maintain();
      if (cfgOn && sock && sock.readyState === 1) { ask(1); ask(2); }
    }, 250);
  }
  const t = setInterval(() => { start(); if (started) clearInterval(t); }, 500);
  if (typeof BaseInstrument === 'function' && typeof registerInstrument === 'function')
    registerInstrument('dh8dfs-bridge', class extends BaseInstrument { get templateID() { return 'DH8D_BRIDGE'; } get isInteractive() { return false; } });
})();
