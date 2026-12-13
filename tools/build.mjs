import { build } from 'esbuild'
import fs from 'node:fs'
const result = await build({
  entryPoints: ['src/game.js'],
  bundle: true,
  write: false,
  minify: true,
  format: 'iife',
  loader: { '.jpg': 'dataurl', '.hdr': 'dataurl', '.glb': 'dataurl' },
})
const html = fs
  .readFileSync('src/index.html', 'utf8')
  .replace('/*STYLE*/', () => fs.readFileSync('src/ui.css', 'utf8'))
  .replace('/*GAME*/', () => result.outputFiles[0].text.replaceAll('</script', '<\\/script'))
fs.mkdirSync('dist', { recursive: true })
fs.writeFileSync('dist/index.html', html + '\n<!-- ' + fs.readFileSync('NOTICE.txt', 'utf8') + ' -->')
