// Makes docs/images/cablage.pdf (A3) from cablage.svg, which is the source to edit.
// Usage: node tools/render-wiring.js [PREVIEW.png]   Needs Playwright with Chromium.
const fs = require('fs'), path = require('path');
const { chromium } = require('playwright');

(async () => {
  const images = path.join(__dirname, '../docs/images');
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1600, height: 1130 }, deviceScaleFactor: 2 });
  await page.setContent('<style>@page{size:420mm 297mm;margin:0}body{margin:0}svg{display:block;width:100%;height:auto}</style>' +
    fs.readFileSync(path.join(images, 'cablage.svg'), 'utf8'));
  if (process.argv[2]) await page.screenshot({ path: process.argv[2] });
  await page.pdf({ path: path.join(images, 'cablage.pdf'), width: '420mm', height: '297mm', printBackground: true, pageRanges: '1' });
  await browser.close();
})();
