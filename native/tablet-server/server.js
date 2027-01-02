// LAN server for the DH8D tablet. The WASM gauge cannot listen, so this process does.
// It serves the captured 1536 x 1024 picture and writes taps back into the aircraft work folder.
'use strict';
const fs = require('fs');
const http = require('http');
const os = require('os');
const path = require('path');

const ROOT = __dirname;
const PAGE = fs.readFileSync(path.join(ROOT, 'index.html'));

function workDirs() {
  if (process.env.DH8D_WORK) return [process.env.DH8D_WORK];
  const home = os.homedir();
  const out = [];
  const app = process.env.APPDATA || path.join(home, 'AppData', 'Roaming');
  const local = process.env.LOCALAPPDATA || path.join(home, 'AppData', 'Local');
  out.push(path.join(app, 'Microsoft Flight Simulator 2024', 'WASM', 'MSFS2024', 'dh8d-fs', 'work'));
  out.push(path.join(local, 'Packages', 'Microsoft.Limitless_8wekyb3d8bbwe', 'LocalState', 'WASM', 'MSFS2024', 'dh8d-fs', 'work'));
  out.push(path.join(app, 'Microsoft Flight Simulator', 'WASM', 'MSFS2020', 'dh8d-fs', 'work'));
  out.push(path.join(app, 'Microsoft Flight Simulator', 'Packages', 'dh8d-fs', 'work'));
  return out;
}

function findWork() {
  for (const dir of workDirs()) {
    try { if (fs.statSync(dir).isDirectory()) return dir; } catch (e) { /* not this install */ }
  }
  return workDirs()[0];
}

function readCfg(dir) {
  let on = 0, port = 6767;
  try {
    const text = fs.readFileSync(path.join(dir, 'dh8d_efb.cfg'), 'utf8');
    for (const line of text.split(/\r?\n/)) {
      const i = line.indexOf('=');
      if (i < 0) continue;
      const k = line.slice(0, i).trim(), v = line.slice(i + 1).trim();
      if (k === 'web_on') on = v === '1' ? 1 : 0;
      if (k === 'web_port') {
        const n = parseInt(v, 10);
        if (n >= 1 && n <= 65535) port = n;
      }
    }
  } catch (e) { /* defaults until the tablet has saved */ }
  return { on, port };
}

function lanUrls(port) {
  const urls = [];
  const nets = os.networkInterfaces();
  for (const name of Object.keys(nets)) {
    for (const n of nets[name] || []) {
      if (n.family === 'IPv4' && !n.internal) urls.push('http://' + n.address + ':' + port);
    }
  }
  return urls;
}

let work = findWork();
let seq = 1;
let live = 1;
let server = null;
let bound = 0;
const events = [];

function beat() {
  work = findWork();
  try { fs.writeFileSync(path.join(work, 'dh8d_efb_web.live'), String(++live)); } catch (e) { /* work folder appears after the first flight */ }
  const cfg = readCfg(work);
  if (!server || cfg.port !== bound) listen(cfg.port);
}

function listen(port) {
  if (server) { try { server.close(); } catch (e) { /* rebind */ } server = null; }
  server = http.createServer(onReq);
  server.on('error', (err) => { console.error('tablet server: ' + err.message); });
  server.listen(port, '0.0.0.0', () => {
    bound = port;
    console.log('DH8D tablet server on port ' + port);
    for (const u of lanUrls(port)) console.log('iPad: ' + u);
    console.log('Work folder: ' + work);
  });
}

function send(res, code, type, body) {
  res.writeHead(code, { 'Content-Type': type, 'Cache-Control': 'no-store', 'Access-Control-Allow-Origin': '*' });
  res.end(body);
}

function onReq(req, res) {
  const url = req.url.split('?')[0];
  if (req.method === 'GET' && (url === '/' || url === '/index.html')) return send(res, 200, 'text/html; charset=utf-8', PAGE);
  if (req.method === 'GET' && url === '/status') {
    const cfg = readCfg(work);
    let frame = 0;
    try { frame = parseInt(fs.readFileSync(path.join(work, 'dh8d_efb_web.seq'), 'utf8'), 10) || 0; } catch (e) { frame = 0; }
    return send(res, 200, 'application/json', JSON.stringify({ on: cfg.on, port: cfg.port, frame: frame, work: work }));
  }
  if (req.method === 'GET' && url === '/frame.jpg') {
    try {
      const jpg = fs.readFileSync(path.join(work, 'dh8d_efb_web.jpg'));
      return send(res, 200, 'image/jpeg', jpg);
    } catch (e) {
      return send(res, 503, 'text/plain', 'No tablet picture yet. Turn Serve the tablet on, and leave the flight loaded.');
    }
  }
  if (req.method === 'POST' && url === '/input') {
    let body = '';
    req.on('data', (c) => { if (body.length < 2000) body += c; });
    req.on('end', () => {
      const line = String(body || '').trim();
      if (!/^(tap|down|move|up|wheel) /.test(line)) return send(res, 400, 'text/plain', 'bad input');
      events.push('seq ' + (++seq) + '\n' + line);
      if (events.length > 40) events.shift();
      try { fs.writeFileSync(path.join(work, 'dh8d_efb_web.in'), events.join('\n') + '\n'); send(res, 200, 'text/plain', 'ok'); }
      catch (e) { send(res, 500, 'text/plain', 'work folder not writable'); }
    });
    return;
  }
  send(res, 404, 'text/plain', 'not found');
}

beat();
setInterval(beat, 1000);
