// usage: node render.js preview t1,t2,...   |   node render.js film <outdir>
const { chromium } = require('playwright');
const { spawn } = require('child_process');
const path = require('path');
const FPS = 30, url = 'file://' + path.join(__dirname, 'film.html');

async function open(browser) {
  const page = await browser.newPage({ viewport: { width: 1080, height: 1920 }, deviceScaleFactor: 1 });
  page.on('pageerror', e => console.error('PAGE ERROR', e.message));
  await page.goto(url, { waitUntil: 'domcontentloaded' });
  await page.evaluate(() => window.ready);
  return page;
}

(async () => {
  const browser = await chromium.launch();
  const mode = process.argv[2];
  if (mode === 'preview') {
    const page = await open(browser);
    for (const t of process.argv[3].split(',')) {
      await page.evaluate(x => window.seek(x), +t);
      await page.screenshot({ path: path.join(__dirname, `prev_${t}.jpg`), type: 'jpeg', quality: 80 });
    }
  } else {
    const out = process.argv[3];
    const scene = async k => {
      const page = await open(browser);
      const ff = spawn('ffmpeg', ['-v', 'error', '-y', '-f', 'image2pipe', '-framerate', String(FPS), '-c:v', 'mjpeg', '-i', '-',
        '-c:v', 'libx264', '-preset', 'medium', '-crf', '16', '-pix_fmt', 'yuv420p', path.join(out, `block0${k}.mp4`)], { stdio: ['pipe', 'inherit', 'inherit'] });
      for (let i = 0; i < FPS * 10; i++) {
        await page.evaluate(x => window.seek(x), (k - 1) * 10 + i / FPS);
        const buf = await page.screenshot({ type: 'jpeg', quality: 93 });
        if (!ff.stdin.write(buf)) await new Promise(r => ff.stdin.once('drain', r));
      }
      ff.stdin.end();
      await new Promise(r => ff.on('close', r));
      await page.close();
      console.log('scene', k, 'done');
    };
    await Promise.all([1, 2, 3, 4, 5, 6].map(scene));
  }
  await browser.close();
})();
