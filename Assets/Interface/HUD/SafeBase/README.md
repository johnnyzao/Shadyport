# Eliminação Base e Cofre

Aprovados pelo jogador em 20 de dezembro de 2026 na comparação das rajadas da Duna, opção 05. A confirmação aplica-se a todas as eliminações atribuídas pelo servidor. Derrubar ou assistir não ativa o efeito. A sequência mantém o contador e usa sempre Base. As cinco variantes Series13_2 a Series13_6 ficam reservadas para Prestige, sem desbloqueio por série.

BaseCofre.png usa a caveira Series13_1 e a bala de espingarda do HUD. O atlas RGBA de 2048 × 2048 tem 52 fotogramas úteis a 60 fps, em células de 256 × 256 por ordem de leitura. A pausa e o desvanecimento já estão incluídos. A bala entra aos 56 ms. O original fica preservado.

BaseEstouro.png preserva a primeira variante com notas. BaseSangria.png é a variante Sangria do Estouro, aprovada em 20 de dezembro de 2026. As seis notas perdem o vermelho com a caveira entre 283 e 600 ms e soltam uma gota cada. A animação é desenhada a 132 × 132 unidades do HUD com o mesmo tempo de contacto. A vers�o ativa SangriaQueda.png faz a caveira acompanhar as notas no final, mantendo as trajet�rias das seis notas e das gotas.

EscudoPerfuracao.png � a Rutura, com a perfura��o da proposta 03 e tr�s fragmentos separados pelas pr�prias fendas. O HUD usa 100 � 100 unidades, 50 c�lulas a 60 fps e termina aos 820 ms. Tools/Series13/import_cofre.py importa os dois atlas ativos e o Cofre. Com -EstouroOnly atualiza apenas as imagens.

O Cofre isolado mant�m o ganho 0,19 e entra aos 56 ms. Com disparo local nos �ltimos 350 ms e canal das armas ativo, entra aos 110 ms com ganho 0,65. O Farol reduz os disparos locais Estaleiro em 5 dB durante 75 ms no impacto com recupera��o em 70 ms. No Cofre reduz em 12 dB durante 180 ms e recupera em 150 ms. Quando coincidem, s� a redu��o mais forte se aplica. Para comparar duas rajadas da Duna, usar -ShadyportCofreBurst -ShadyportAudioProbeFarol -ShadyportAudioProbe=<pasta> -ShadyportAudioProbeVolume=100. S� a segunda rajada inclui a confirma��o de elimina��o.

O headshot usa o impacto normal conforme a proteção. Só a mira o distingue. Para medir na TestZone, usar -ShadyportHitDistanceProbe -ShadyportCofreProbe -ShadyportAudioProbe=<pasta> -ShadyportAudioProbeVolume=100. A sequência é corpo, proteção, quebra, cabeça e Cofre. Comparar janelas de 400 ms após o processamento Farol com as categorias a 100%.

Series13_Cofre.wav é a edição aprovada de 5.mp3, ElevenLabs Sound Effects v2, uma tomada de 6 créditos. Parâmetros em 5.json. Corte, filtro, reforço grave, saturação suave e harmónicos. PCM16 mono a 48 kHz, 360 ms. SHA-256 B4368E53262B4184CADD0CD5776FADB6AAA0EF4724C11A7D600B8E93D1B53D44. Os disparos e os impactos são reproduzidos à parte pelo jogo.
