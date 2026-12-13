import * as T from 'three'
import { HDRLoader } from 'three/addons/loaders/HDRLoader.js'
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js'
import sky from '../assets/qwantani_dusk_2_puresky_hdri.hdr'
import asphalt from '../assets/asphalt_02_Diffuse.jpg'
import asphaltN from '../assets/asphalt_02_nor_gl.jpg'
import pave from '../assets/concrete_pavement_02_Diffuse.jpg'
import paveN from '../assets/concrete_pavement_02_nor_gl.jpg'
import wall from '../assets/concrete_wall_004_Diffuse.jpg'
import brick from '../assets/brick_wall_10_Diffuse.jpg'
import person from '../assets/courier.glb'
export async function load() {
  const tex = {}
  const loader = new T.TextureLoader()
  await Promise.all(
    Object.entries({ asphalt, asphaltN, pave, paveN, wall, brick }).map(async ([key, url]) => {
      const m = await loader.loadAsync(url)
      m.wrapS = m.wrapT = T.RepeatWrapping
      m.anisotropy = 4
      if (!key.endsWith('N')) m.colorSpace = T.SRGBColorSpace
      tex[key] = m
    }),
  )
  tex.sky = await new HDRLoader().loadAsync(sky)
  tex.hero = (await new GLTFLoader().loadAsync(person)).scene
  return tex
}
