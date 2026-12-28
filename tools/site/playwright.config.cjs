const path = require('node:path');
// Exercise the Mac's WebGL driver when available. The software device
// also composites every page in headless Chromium, stalling atlas input.
const nativeGPU=process.platform==='darwin' && process.env.DC_SWIFTSHADER!=='1';
const args=nativeGPU?['--enable-gpu']:['--enable-unsafe-swiftshader','--use-angle=swiftshader'];
if(!nativeGPU && process.platform==='darwin')args.push('--disable-gpu-compositing');
module.exports = {
  testDir: __dirname,
  testMatch: /(preview|wardrobe|voices|review|atlas|topology|armoury|overdrive|navigation|world-builder|field-notes)\.spec\.cjs$/,
  outputDir: path.resolve(__dirname,'../../captures/local/site/results'),
  reporter: 'line', workers: 1, timeout: 110000,
  use: {
    actionTimeout:7500, navigationTimeout:15000,
    viewport:{width:1440,height:900}, deviceScaleFactor:1,
    reducedMotion:'reduce',
    launchOptions:{args}
  }
};
