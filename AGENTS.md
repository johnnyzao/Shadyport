# Shadyport

## Leitura obrigatória por tarefa

Estas páginas fazem parte das instruções do projeto para todos os agentes. Em consultas sem execução, se o pedido ficar integralmente resolvido pelas regras aqui presentes e pelos dados fornecidos, responde diretamente. Esta dispensa não se aplica a decisões em aberto, aprovações, alterações, entregas ou validações. Nos restantes casos, antes de agir lê integralmente as páginas aplicáveis, incluindo áreas afetadas indiretamente. Agrupa as leituras independentes numa chamada e reutiliza as páginas já lidas se continuarem atuais. Acumula as regras de todas as áreas envolvidas. Se faltar uma página, recupera-a antes do trabalho que depende dela. Os caminhos em código referem-se à raiz do projeto.

- [Estúdio](Docs/Regras/Estudio.md) antes de iniciar produção, distribuir responsabilidades, rever ou entregar trabalho. Confirma decisões na conversa e na documentação da área.
- Quando houver uma decisão em aberto, aplica automaticamente a [consulta de referências externas](Docs/Regras/Estudio.md#referências-externas) da área antes de propor ou implementar uma solução.
- [Desenvolvimento e entrega](Docs/Regras/Desenvolvimento.md) antes de alterar código ou conteúdo, abrir o jogo, compilar, testar, atualizar live ou empacotar. Usa Development, a fila de compilação e Tools/Testar.py para testes Unreal. Preserva as janelas abertas.
- [Interface, itens e idiomas](Docs/Regras/Interface.md) para menus, HUD, mapa, ícones, qualquer item, veículo ou objeto jogável, texto visível ou pastas de código. Mantém o catálogo K. Texto visível em inglês, tradução PT-PT em Source/Shadyport/Core/ShadyportPortuguese.inl no mesmo trabalho, preservando identificadores e correspondência literal das chaves. Corre python Tests/idiomas.py no fim.
- [Jogo](Docs/Regras/Jogo.md) para modos, destinos, testes de jogo, personagens, armas, veículos, controlos, definições, HUD, mira ou câmara. Só terceira pessoa. FOV fixo 94° e 85° a apontar sobre o ombro com o botão direito. Disparar sozinho preserva a vista. Mira Segurar e ombro direito por defeito, N troca de ombro, sem troca automática. Preserva a bolinha e códigos FUGA. Valida mudanças no Unreal.
- [Animação](Docs/Regras/Animacao.md) para qualquer pose, movimento de personagem, interação, equipamento na mão, contacto, IK ou animação, incluindo estudos e previews. Valida a anatomia fotograma a fotograma.
- [Som](Docs/Regras/Som.md) antes de criar, rever ou integrar áudio de armas, incluindo recargas e estudos.

Se a base do Estaleiro 07 estiver indisponível, usa a pasta `Galeria/` do [kit de recuperação](.artifacts/Estaleiro07-Previews.zip), conforme as regras partilhadas.

## Pipeline de assets 2D e 3D

Lê [Assets](Docs/Regras/Assets.md) antes de trabalhar em assets 2D ou 3D, Blender, GLB, Tripo, armas, veículos, som, animação, mocap, vídeo, trailers ou cinemáticas. Para decidir se deves usar Tripo, aplica primeiro a regra de gráficos e créditos abaixo.

Para construção modular da cidade, pesquisa de recursos urbanos ou ensaios de cenário na Cave da base, começa pelo [índice de recursos](RESOURCE_INDEX.md) e aplica [shadyport-city](.agents/skills/shadyport-city/SKILL.md) em conjunto com shadyport-graphics.

Nos acabamentos de cenários, segue o [método da Cave](Docs/Regras/Assets.md#método-da-cave). Testa primeiro materiais PBR e iluminação sobre a geometria existente. Valida no Unreal antes de aplicar a solução a outras zonas. Trata a remodelação como trabalho separado.

Para skins, estampados e variantes de acabamento de peças já aprovadas, usa [shadyport-skins](.agents/skills/shadyport-skins/SKILL.md) de forma autónoma. Altera apenas a superfície e preserva o molde, os UV e o rig.

## Git e entregas

- Trabalha sempre na `main`. Faz os commits autorizados diretamente na `main` e envia-os para `origin/main`. Não cries nem publiques branches paralelas.
- Todos os agentes e subagentes devem trabalhar sem stashes em todo o repositório. Não uses `git stash` nem operações que criem stashes automaticamente. Usa `--no-autostash` nas operações que o suportem. Preserva as alterações locais no diretório de trabalho e, se necessário, guarda uma cópia de segurança em `output/` antes de integrar alterações.
- Antes de enviar, atualiza as referências remotas e integra na `main` o trabalho entretanto publicado pelos colegas. Preserva as alterações locais e confirma no remoto que a `main` contém os commits entregues. Nunca forces a escrita na `main`.

O ponto de contacto do Shadyport é a conversa do líder no BitBuddies. Consulta a conversa e a documentação da área para recuperar decisões, entregas e dependências. Confirma o estado atual antes de retomar trabalho e dá precedência às instruções mais recentes do utilizador.

- O orquestrador recebe pedidos e responde a dúvidas, mudanças de prioridade e pedidos de estado durante a execução. Mantém a conversa disponível, delega trabalho independente em segundo plano e reúne os resultados aqui. Evita pedir ao utilizador que transporte mensagens entre agentes.
- Para tarefas pequenas, trabalha diretamente. Para tarefas independentes, escolhe especialistas por necessidade, normalmente um e no máximo dois em simultâneo. Define o objetivo, os ficheiros de cada um, os testes e a entrega. Os agentes devolvem resultados e riscos ao orquestrador e não delegam de novo.
- Confirma se outra execução já está a tratar do pedido. Um terminal aberto não comprova atividade e um estado interrompido pode estar desatualizado. Cruza a última mensagem, atividade recente e ficheiros. Evita retomar uma sessão em duplicado.
- Atribui cada ficheiro partilhado a um único responsável de cada vez. Coordena compilações, empacotamentos e medições de desempenho. Preserva os jogos que o utilizador tem abertos e o arquivo das cópias antigas.
- O orquestrador verifica o resultado conjunto, distingue o que está na raiz do que só existe numa cópia e atualiza o registo quando mudar uma decisão, entrega ou pendência relevante. Não marques uma funcionalidade como integrada apenas porque passou em testes isolados.

## Modo Bulk automático

Antes de editar o jogo, integrar, compilar ou atualizar live, lê e segue [Bulk](Docs/Regras/Bulk.md). Regista `python Tools/Bulk.py editar "tarefa"` antes de escrever e renova a cada 30 minutos, com --root na cópia. Consulta estado e pronto. Só o coordenador compila. Valida no Unreal antes de fechar. Consultas, documentação e testes isolados estão dispensados do registo.

## Pasta de testes

- Em todos os testes do Shadyport, incluindo os dos subagentes, guarda os ficheiros gerados em `output/` junto de `Shadyport.uproject`. Cria uma subpasta por execução para os scripts temporários, capturas, vídeos, logs, relatórios e previews de teste.
- Resolve o caminho a partir da raiz do Shadyport, mesmo que a conversa comece noutra pasta. Passa esse destino às ferramentas de teste e de captura. Nunca uses as pastas datadas de `Documentos\Codex` para estes ficheiros.
- No fim, limpa apenas os temporários da tua execução. Preserva os resultados pedidos e as previews em revisão. Os testes de regressão reutilizáveis continuam em `Tests/`.

## Previews e direção artística

Antes de qualquer preview, direção artística ou som, lê [Previews e som](Docs/Regras/Previews.md). No Codex pede e aguarda autorização explícita antes de criar ou atualizar previews ou definir ou rever direção artística. Usa obrigatoriamente Astra 6.3 low para estas tarefas e Astra 6.3 para criar ou rever sons. Sem modelo disponível, comunica o bloqueio. Previews só no Chrome de desktop com movimento completo.

## Previews com ações

Segue a regra partilhada e o Estaleiro 07 conforme [Previews com ações](Docs/Regras/Previews.md#previews-com-ações).

## Lançar versão alpha tester

Quando o utilizador pedir «Lançar versão alpha tester», ou algo equivalente, segue os passos de [Lançar uma versão](Docs/Instalador.md#lançar-uma-versão). Entrega o jogo aos testers pelo instalador, com a mensagem no Discord.

- Lança a Alpha Tester sempre em **Development**. Mesmo com `-SkipPackage`, exige a confirmação do Unreal no teste do pacote e a correspondência SHA-256 do executável no ZIP.
- Lança só por ordem explícita do utilizador, quando houver razão para os testers atualizarem e o jogo estiver estável. Um commit, um ajuste ou um pacote de teste não são motivo para lançar. Cada versão obriga todos a descarregar o jogo inteiro e a ter o mesmo número.
- Parte da `main` sincronizada com `origin/main` e sem alterações por commitar em `Source/`, `Content/` ou `Config/`. Se houver trabalho de outra sessão, pára e diz de quem é ou que ficheiros são. Não o commites, guardes nem desfaças para poderes lançar.
- Prepara e testa primeiro, sem publicar. Se um teste falhar, não lances: explica a falha e o que falta para ficar estável.
- Antes de publicar, mostra a versão, as notas, os testes e os limites, com o texto do Discord, e pede um único sim. Esse sim cobre o commit da versão, a publicação no GitHub e a mensagem.
- Nunca substituas uma versão publicada. Corrige e lança o número seguinte.
