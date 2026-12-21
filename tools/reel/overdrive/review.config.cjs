const path = require('node:path');
module.exports = {
  testDir: __dirname, testMatch: /review\.spec\.cjs$/, workers: 1, timeout: 180000,
  outputDir: path.resolve(__dirname, '../../../build/overdrive/browser'),
  use: { viewport: {width: 1460, height: 936}, reducedMotion: 'reduce',
    actionTimeout: 10000, navigationTimeout: 55000,
    launchOptions: {args: ['--enable-unsafe-swiftshader', '--use-angle=swiftshader']} }
};
