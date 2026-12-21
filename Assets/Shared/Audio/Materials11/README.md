# Materiais 11 · Impactos

Escolha aprovada na galeria Materiais 11. Cinema para metal, chapa de veículo, madeira, tijolo e pedra. Direto 10 para faróis. Vidro comum a janelas e carros e pneu original usam os oito WAV de PaineisV4. Mantêm-se em arquivo os Panel de PaineisV4 e os Lamp de FaroisV1. Os impactos sem correspondência ficam em silêncio. O áudio da personagem é independente.

O manifesto approved.csv identifica as 27 tomadas pelo SHA256 do PCM. sources.txt lista as fontes CC0 do estudo, incluindo Kenney. Não foram gerados sons adicionais na integração.

Para reimportar os 19 WAV no Unreal 5.9, executar Tools/Audio/import_support.py com -run=pythonscript e -FugaMateriais11. Acrescentar -FugaVerifySupport para apenas verificar. Executar Tests/test_materials_audio.py para conferir fontes e pacotes.

Para ouvir a sequência de controlo, abrir /Game/Shadyport/Maps/Menu em Development com -game -FugaWardrobe -FugaMaterialsProbe -FugaAudioProbe=<pasta>. O teste usa componentes com materiais da paleta e reproduz os oito grupos em sequência. Não verifica a cobertura de cada fachada no mapa. A classificação de tijolo requer M_brick ou a etiqueta Brick.
Na verificação de 14/12/2026, Baia.umap não apresentou referência direta a M_brick. Falta confirmar a colocação em partida. A cor brick no gerador não basta para classificar uma parede.
