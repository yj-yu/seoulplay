// Use the same authored body sections as the original coupe. The Blender
// pass builds its own UV plate and lighting, so no UI canvas is needed.
import fs from 'node:fs'
import {Group} from 'three'
import {streets} from '../../src/layout.js'
const dir = new URL('./_work/', import.meta.url)
fs.mkdirSync(dir,{recursive:true})
global.document = {createElement(){return {getContext(){return {
 createRadialGradient(){return {addColorStop(){}}},fillRect(){},fillText(){}
}}}}}
const {coupe}=await import('../../src/car.js')
const car=coupe(new Group())
const round=x=>+x.toFixed(6)
function exportMesh(root){
 return root.children.filter(o=>o.isMesh).map(({material:m,geometry:g})=>({
  color:m.color.getHexString(),emission:m.isMeshBasicMaterial,
  position:Array.from(g.attributes.position.array,round),
  normal:Array.from(g.attributes.normal.array,round),
  uv:Array.from(g.attributes.uv.array,round)
 }))
}
fs.writeFileSync(new URL('coupe.json',dir),JSON.stringify({
 body:exportMesh(car.body.children[0]),wheel:exportMesh(car.wheels[0]),
 streets:streets(JSON.parse(fs.readFileSync(new URL('../../assets/euljiro.json',import.meta.url))))
}))
