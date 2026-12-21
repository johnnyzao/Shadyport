## Anatomia obrigatória das animações

- Nenhuma pose, chave ou fotograma intermédio pode ultrapassar a amplitude articular humana. Medem-se os ângulos a partir da pose de referência:

  | Articulação | Amplitude |
  | --- | --- |
  | Anca | flexão de -20° a 120°, abdução de -25° a 45°, rotação de ±40° |
  | Joelho | 0° a 150° |
  | Tornozelo | flexão de -20° a 50°, inclinação lateral de ±20° |
  | Ombro | extensão até 60°. A clavícula acompanha a elevação e a protração do braço (ritmo escapuloumeral) |
  | Cotovelo | 0° a 145° |
  | Punho | flexão de -70° a 75°, desvio de ±25°, prono-supinação de ±95° |
  | Pescoço | inclinação de -60° a 50°, rotação de ±75°, inclinação lateral de ±40° |
  | Coluna | inclinação de -35° a 70°, rotação de ±40°, inclinação lateral de ±35° |

- A torção do braço e da coxa reparte-se pelos ossos de torção. O antebraço e a canela nunca rodam sobre si próprios para lá do limite. Os pés e os dedos dos pés não torcem para compensar a perna.
- Nenhuma parte do corpo entra noutra parte do mesmo corpo, noutra personagem ou no chão. Valida as colisões na malha visível, com as proporções desse corpo e não só com as do esqueleto condutor, incluindo as mãos, os dedos, os pés e as pegas entre duas personagens. A tolerância é de 1,2 cm, que corresponde ao contacto de pele.
- Num contacto entre duas personagens, só uma persegue a outra. A outra mantém um alvo próprio, para os membros não se puxarem em círculo.
- Verifica todas as ações, fotograma a fotograma, antes de mostrar uma preview ou de integrar no Unreal. A referência é o verificador do estudo de knockdown (`anatomia.js` em `output/knock-anim-1217/preview/`, também no `Caido-Estudo01.zip`). Para explorar ou demonstrar amplitudes articulares, *blending*, IK ou transições de forma interativa antes da integração, recomenda-se usar a skill `interactive-explainer` com overlays de limites em modo `Debug`.

### Transição obrigatória entre a arma e a animação

A **Palma** (placa, 2,0 s) e o **Ombro** (kit médico, 5,0 e 5,5 s) são a referência aprovada pelo utilizador a 20 de dezembro de 2026 para a interação com a arma. Todas as animações novas ou refeitas que ocupem as mãos seguem esta transição, à entrada e à saída.

1. **Guardar.** A arma desce até ao coldre na mão, com o gesto de troca de arma acelerado (0,28 s, 1,45×). Se o clipe tiver folga no início, como a cocaína, guarda ao ritmo normal (0,40 s) e segue sem pausa do coldre para o objeto. O objeto só aparece depois de a mão ficar vazia.
2. **Gesto.** As mãos trabalham sem a arma à vista. Ela nunca fica suspensa, nem desaparece ou reaparece na mão.
3. **Sacar.** Arrumado o objeto, as mãos separam-se e a direita vai ao coldre. O saque começa 0,2 s antes do fim do uso e acaba no porte normal. As mãos não correm a juntar-se na arma. Se o fim do clipe ficar apressado, abranda-o e tira o tempo à parte central do gesto.

- A transição cabe na duração do uso e não altera o relógio replicado. O dono e o observador veem o mesmo.
- As passagens entre a transição e o gesto misturam a pose em 0,14 s, sem saltos.
- Um disparo que interrompa o gesto devolve a arma à mão de imediato, sem saque. Se o uso continuar depois do disparo, a arma volta ao coldre (0,28 s) antes de as mãos retomarem o gesto.
- A reparação do carro, a cocaína e os coletes já seguem a transição. Bebida, comida, comprimidos, seringa e reanimação vão ser refeitas e adotam-na nessa altura.
- O som do gesto inclui o guardar e o sacar e segue estes tempos.
- No código, acrescenta o item a `HasBeats` em `ShadyportConsume.cpp`. `GestureBeat` dá a fase da arma e `HandProgress` o tempo do clipe. Noutros gestos, reutiliza o mesmo princípio e o relógio do Gesto10.
- Filma com `Tests/plate_gesture.py` (`--kit` para o kit, `--gesture repair`, `cocaine` ou `vest`) e compara com a referência a entrada e a saída, fotograma a fotograma, parado e a correr, de frente e sobre o ombro. Uma preview sem a arma, como a do browser, não valida esta transição.

### Validação de animações novas ou alteradas

- Aplica esta regra a todas as animações. Usa o **GASPALS** como referência técnica para combinar gestos com locomoção sobre o mocap GASP. Separa as camadas por região do corpo, preserva a passada e resolve as pegas e contactos na pose final. Usa o [porte A/B](../../Docs/Identity/Gesture11.md) como referência de teste. A variante B continua em avaliação e não é a predefinição.
- Na TestZone, compara com a versão aprovada nas mesmas condições. Verifica a malha visível fotograma a fotograma, incluindo entradas, saídas e misturas. Usa `Tests/amplitudes.py` e `Tests/skin.py` quando compatíveis e mede as articulações e contactos em falta com um teste específico. Mantém o limite de 1,2 cm. Confirma que cada modelo previsto aparece na captura e que as mãos mantêm as pegas.
- Para cada ação, cobre os dois ombros e os estados aplicáveis, incluindo repouso, movimento, sprint e mira. Testa as armas, acessórios, mochilas, utilitários e corpos compatíveis. Regista as combinações verificadas, as ausências e as falhas.
- Nas ações de rede, confirma na TestZone com dois clientes que o jogador e o observador veem a animação e as transições corretas. Mede FPS e tempos de fotograma A/B com renderização ativa, após aquecimento, na mesma máquina, resolução, percurso e carga. Regista as condições, repetições e variação. Não declares uma aprovação global a partir de uma amostra ou de um teste só a solo.
