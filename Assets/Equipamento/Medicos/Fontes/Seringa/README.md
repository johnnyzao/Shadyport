# Seringa · estudo isolado em Blender 4.5.15
Abrir index.html por HTTP no Chrome desktop. Uma peça por visor. Detalhe alterna entre o depósito e o polegar. O acabamento PBR pode ser desligado na peça nova. Sem integração ou medição no Unreal.

Original em ../../Assets/Equipamento/Seringa/SM_Seringa.fbx com paleta.json. Referência seringa.png fornecida pelo utilizador. Modelo novo em metros, cerca de 136 mm. Malha para inspeção próxima. Transparência alfa com reflexos de ambiente e realces pintados em UV, sem refração física. Bolhas fixas. A transparência pode variar com a ordem de desenho do visualizador.

Base de metal repetível de VibeTextureDesigner 0.1.0 MIT cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28 em ../rua-vtd/vtd. Receita steel.json, posição planar em maps e resultado em steel. Sem desgaste por curvatura. paint.py gera acabamento direcional, riscos, normal OpenGL, RM linear, vidro e âmbar a 1024 px. Reproduzir com python paint.py e blender -b -P make.py. Mapas incorporados no .blend e no GLB. Galeria baseada em ../med-pbr com licenças de Three.js e fontes locais. Com servidor na porta 8799, check.ps1 recompila a galeria e testa o Chrome usando ../bob-medkit/node_modules.
