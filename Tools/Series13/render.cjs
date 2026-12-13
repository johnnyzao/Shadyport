// Run from the project with playwright-core available on NODE_PATH and Chrome installed.
const { chromium } = require('playwright-core')
const fs = require('node:fs/promises')
const path = require('node:path')
const assets = path.resolve(__dirname, '../../Assets/Interface/HUD/Series13')

async function render() {
  const browser = await chromium.launch({ channel: 'chrome', headless: true })
  try {
    const page = await browser.newPage()
    await page.setContent('<canvas id="effects"></canvas>')
    for (const script of ['mare.js', 'series.js']) {
      await page.addScriptTag({ path: path.join(assets, 'Source', script) })
    }

    for (let rank = 1; rank <= 6; rank++) {
      const result = await page.evaluate(rank => {
        const cell = 256, pad = 16, side = cell + 2 * pad
        const tile = document.createElement('canvas')
        tile.width = tile.height = side
        const ctx = tile.getContext('2d', { willReadFrequently: true })
        const sheet = document.createElement('canvas')
        sheet.width = sheet.height = 8 * cell
        const output = sheet.getContext('2d', { willReadFrequently: true })
        let margin = cell, visible = 0

        for (let i = 0; i < 45; i++) {
          // Undo the gallery clock. The game applies the hit pause and rank duration.
          const elapsed = i / 60 * (1 + .092 * (rank - 1))
          const seconds = elapsed + (elapsed > .074 ? holdTime : 0)
          ctx.clearRect(0, 0, side, side)
          drawMark(ctx, rank, seconds, side / 2, side / 2, 1.214, true, true, false)
          const rgba = ctx.getImageData(0, 0, side, side).data
          let peak = 0
          for (let pixel = 0; pixel < side * side; pixel++) {
            const alpha = rgba[4 * pixel + 3]
            if (!alpha) continue
            const x = pixel % side, y = Math.floor(pixel / side)
            margin = Math.min(margin, x - pad, y - pad, side - pad - 1 - x, side - pad - 1 - y)
            peak = Math.max(peak, alpha)
          }
          if (peak) visible++
          if (i < 42 && !peak || i === 44 && peak) throw Error('Unexpected alpha at frame ' + i)
          output.drawImage(tile, pad, pad, cell, cell, i % 8 * cell, Math.floor(i / 8) * cell, cell, cell)
        }
        if (margin < 1) throw Error('Insufficient padding at rank ' + rank + ': ' + margin)
        return { png: sheet.toDataURL('image/png').split(',')[1], margin, visible }
      }, rank)
      const png = Buffer.from(result.png, 'base64')
      const filename = 'Series13_' + rank + '.png'
      await fs.writeFile(path.join(assets, filename), png)
      console.log(filename, png.length, 'bytes;', result.visible, 'visible frames; margin', result.margin)
    }
  } finally {
    await browser.close()
  }
}
render().catch(error => { console.error(error); process.exitCode = 1 })
