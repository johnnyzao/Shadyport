// Crisp, monochrome cutouts shared by the Slate view and HTML version.
const fs=require('node:fs'),path=require('node:path');
const {Resvg}=require('../.artifacts/bruma-provador/node_modules/@resvg/resvg-js')
const out=path.join(__dirname,'../Assets/Interface/Bruma')
function save(n,s){
 fs.writeFileSync(path.join(out,n+'.svg'),s);
 fs.writeFileSync(path.join(out,n+'.png'),new Resvg(s).render().asPng())
}
const icons=[
 'M12 5Q24 -2 36 5L39 15 38 22 41 22 38 30 35 31 34 36 27 44 21 44 14 36 13 31 10 30 7 22 10 22 9 15Z M13 19L22 22 19 25 14 24Z M35 19L26 22 29 25 34 24Z M24 23L21 31 26 31Z M18 35L24 34 30 35 24 37Z',
 'M6 38Q0 21 8 11L5 12Q11 3 21 4L19 1Q35 2 40 14L43 12Q46 25 40 39L36 28 35 20 33 26 27 20 29 25 19 19 20 24 14 20 11 31 9 27Z',
 'M14 5L19 4Q24 12 29 4L34 5 46 12 41 23 36 20 36 43 12 43 12 20 7 23 2 12Z M17 6L23 18 23 41 25 41 25 18 31 6 24 13Z M14 30L21 27 21 30 14 33Z M27 27L34 30 34 33 27 30Z',
 'M15 10V7Q15 1 24 1T33 7V10Q41 11 41 20V39Q41 45 34 45H14Q7 45 7 39V20Q7 11 15 10Z M19 9H29V7Q29 5 24 5T19 7Z M12 24H36V27H12Z M14 30H18V34H14Z M30 30H34V34H30Z',
 'M1 14L24 2 47 14 24 26Z M1 24L6 21 24 31 42 21 47 24 24 37Z M1 34L6 31 24 41 42 31 47 34 24 47Z',
 'M13 44Q24 41 18 31L12 30 11 23 7 22 11 16Q10 1 27 2Q45 4 38 22Q34 25 34 35L40 44Z',
 'M10 44Q19 37 17 31L12 30 11 23 7 22 11 16Q13 1 27 2 39 2 38 13Q46 13 46 24L43 35 40 30 39 36Q35 31 35 22L30 26Q25 37 36 44Z',
 'M6 5H10V19L18 11Q29 4 39 14T41 36Q32 47 13 41L15 36Q32 43 37 32 42 21 34 16T16 19L12 23H24V28H5Z'
]
save('Categorias','<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="128" viewBox="0 0 384 48">'+icons.map((d,i)=>'<path fill="white" fill-rule="evenodd" transform="translate('+48*i+' 0)" d="'+d+'"/>').join('')+'</svg>')
save('Estudio','<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="512"><defs><radialGradient id="l" cx="68%" cy="47%" r="74%"><stop stop-color="#dfd8cd"/><stop offset=".37" stop-color="#98a5ac"/><stop offset=".73" stop-color="#48606e"/><stop offset="1" stop-color="#273b49"/></radialGradient><linearGradient id="g" x2="0" y2="1"><stop stop-color="#0b1821" stop-opacity=".46"/><stop offset=".19" stop-color="#1f2c37" stop-opacity="0"/><stop offset=".77" stop-color="#172530" stop-opacity="0"/><stop offset="1" stop-color="#12212c" stop-opacity=".39"/></linearGradient></defs><rect width="100%" height="100%" fill="url(#l)"/><rect width="100%" height="100%" fill="url(#g)"/></svg>')
