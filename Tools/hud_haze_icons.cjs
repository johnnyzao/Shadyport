// node Tools/hud_haze_icons.cjs — needs `npm install --prefix .artifacts/bruma-provador @resvg/resvg-js@2.6.2`.
const fs = require('node:fs');
const path = require('node:path');
const { Resvg } = require(require.resolve('@resvg/resvg-js', {
    paths: [path.join(__dirname, '../.artifacts/bruma-provador'), __dirname]
}));

const hud = path.join(__dirname, '../Assets/Interface/HUD');
const names = ['bag', 'tide-gt', 'ferry', 'lighthouse', 'compass'];
const cell = 128, columns = 4, rows = 2;
const tiles = names.map((name, i) => {
    const source = fs.readFileSync(path.join(hud, 'HazeIcons/Cobalt', name + '.svg'), 'utf8');
    const x = (i % columns) * cell, y = Math.floor(i / columns) * cell;
    // Scale the entire viewBox, keeping the approved transparent margin in each cell.
    const size = 'width="96" height="96" viewBox="0 0 96 96"';
    if (!source.includes(size)) throw new Error('Unexpected Bruma viewBox in ' + name);
    return source.replace(size, `x="${x}" y="${y}" width="${cell}" height="${cell}" viewBox="0 0 96 96"`);
});
const sheet = `<svg xmlns="http://www.w3.org/2000/svg" width="${columns * cell}" height="${rows * cell}">${tiles.join('')}</svg>`;
const image = new Resvg(sheet, { font: { loadSystemFonts: false } }).render();
fs.writeFileSync(path.join(hud, 'BrumaIcons.png'), image.asPng());
