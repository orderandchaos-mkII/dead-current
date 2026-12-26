const path = require('node:path');
module.exports = {
  testDir: __dirname,
  testMatch: /(preview|wardrobe|voices|review|atlas|topology|armoury|overdrive|navigation|world-builder|field-notes)\.spec\.cjs$/,
  outputDir: path.resolve(__dirname,'../../captures/local/site/results'),
  reporter: 'line', workers: 1, timeout: 110000,
  use: {
    actionTimeout:7500, navigationTimeout:15000,
    viewport:{width:1440,height:900}, deviceScaleFactor:1,
    reducedMotion:'reduce',
    launchOptions:{args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']}
  }
};
