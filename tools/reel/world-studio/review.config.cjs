const path=require('node:path');
module.exports = {
  testDir: __dirname, testMatch: /review\.spec\.cjs$/, workers: 1, timeout: 60000,
  outputDir: path.resolve(__dirname, '../../../build/world-studio-reel/browser'),
  use: {viewport:{width:1460,height:936},reducedMotion:'reduce',
        navigationTimeout:12000,actionTimeout:8000},
};
