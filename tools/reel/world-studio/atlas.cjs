// Use the live Field Atlas address already published in the web app.
const fs = require('node:fs');
const path = require('node:path');
const html = fs.readFileSync('docs/atlas/index.html','utf8');
const url = html.match(/<link rel="canonical" href="([^"]+)"/)[1];
const vendor = 'qrcode-terminal/vendor/QRCode';
const lib = require.resolve(vendor, {paths:[process.cwd(),
    path.resolve(path.dirname(process.execPath), '../lib/node_modules/npm')]});
const QRCode = require(lib);
const correction = require(path.join(path.dirname(lib),'QRErrorCorrectLevel'));
const qr = new QRCode(-1, correction.M);
qr.addData(url);
qr.make();
const rows = qr.modules.map(row => row.map(v=>v?'1':'0').join(''));
fs.writeFileSync('build/world-studio-reel/atlas.qr', [url,...rows,''].join('\n'));
console.log(url, rows.length);
