# ArmorPlate · placa balística

Conceito do jogador e modelo V3 aprovado em 20 de dezembro de 2026. A Carvão fica arquivada. O artigo 19 mantém o nome, os preços, os cinco coletes e a ação de aplicação. A frente com as faixas corresponde ao lado da antiga inscrição. A fita com o X fica do lado do corpo.

## Fontes
- ArmorPlate.blend com mapas empacotados e ArmorPlate.glb autónomo. Blender 4.5.15. 93 768 triângulos, largura 19,8 cm e altura com fita de cerca de 25,3 cm. O jogo centra a caixa e ajusta a altura para 25 cm. Colisão simples UBX. Nanite ativo.
- Conceito do jogador em reference.png. Trama e máscaras próprias. Base de nylon VibeTextureDesigner, revisão cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28. Para regenerar, copiar esta pasta para uma pasta de trabalho vazia. Correr paint.py com NumPy e OpenCV e depois blender -b -P build.py nessa cópia. O GLB guarda normal OpenGL, invertida uma vez na importação. RM linear com rugosidade em G e metal em B. As duas linhas são geometria com cor e rugosidade constantes.
- Icones2D/ArmorPlate.png é o recorte ilustrado gerado a partir da frente aprovada. Na raiz correr python Assets/Equipment/ArmorPlate/Icons2D/gerar.py Assets/Interface/Inventory/T_Field_19.png para gerar o inventário e o cartão Sombra.
- Exportar na raiz com blender -b -P Assets/Equipment/ArmorPlate/export_plate.py -- output/ArmorPlate01/ue. Importar com Tools/Testar.py -n 1 e UnrealEditor-Cmd -run=pythonscript apontado a import_plate.py em NullRHI. Acrescentar -ArmorPlateVerify para verificar sem gravar.

## Validação
Khronos GLB sem erros nem avisos. Testes no motor em Tests/armorplate.py e Tests/plates_network.py, sempre através de Tools/Testar.py com 1 e 3 instâncias respetivamente.

### Resultado na raiz
Unreal Development de 20 de dezembro de 2026. BASTILHA_IMPORT e BASTILHA_VERIFY passaram. Tests/armorplate.py passou na TestZone com inventário, atalho 3, malha em uso, consumo, 25 de proteção e cartão único no K. Capturas e logs em output/ArmorPlate01/use/. Idiomas passou com 1755 textos.
PlatePose registou id 19 ok 1 nas quatro passagens a solo e nas quatro do anfitrião, com libertação 15 em ambos. O teste agregado falhou no artigo 18 e o cliente remoto excedeu o tempo limite. Em placas_rede o perfil iniciou sem mochila nem colete. Validação dos cinco coletes e inspeção visual dos contactos em rede pendentes. Logs em output/plate-f0d7fadb48434b7188d7cbccd7edb441 e output/ArmorPlate01/rede.log.
