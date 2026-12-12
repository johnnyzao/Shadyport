# FUGA · Uma entrada para jogar, uma pasta por família de recursos

Proposta de organização · 12 de dezembro de 2026

**Para jogar hoje**, abre `Builds/FUGA/Windows/Fuga.exe`. É o lançador do pacote Windows 0.4.0 otimizado. O segundo `Fuga.exe`, dentro de `Fuga/Binaries/Win64`, pertence à mesma instalação.

**Para testar alterações recentes**, usa o projeto de desenvolvimento. O atalho `FUGA Live` atual vai direto para a Base. O pacote Windows ainda não inclui as alterações recentes de som de Estalo, Lambda e Ecos nem as novas peças de recarga.

## 1. O que aparece quando entras

Deixaria **Jogar FUGA** como único atalho na raiz. Durante os testes, abriria o menu do projeto em modo de jogo, com Live Coding. O menu já tem A minha base, Mostruário, Inventário, Personalizar, Campo de treino, Pista de testes, Simulação e Sair. Mantinha estas opções enquanto forem úteis.

Para isso, acrescentaria a opção **`Live -Menu`** a `Tools/Fuga.ps1`. É uma opção proposta. Usaria o mapa `/Game/Fuga/Maps/Mostruario` sem o parâmetro `?Base` e sem abrir o editor completo. Os acessos específicos, como a vista aérea da Foz e a sala de estudo da Caldeira, ficariam em `Tools/Atalhos/`. Atualizaria as ligações dos guias e as regras do Git para manter os atalhos locais.

## 2. Onde trabalhar

Esta árvore mostra a organização proposta para os ficheiros que editamos. As pastas técnicas do Unreal continuam ao lado de `Fuga.uproject`.

```text
FUGA/
├── Jogar FUGA.lnk
├── Fuga.uproject
├── Assets/                        originais editáveis
│   ├── Armas/Estaleiro/
│   ├── Granadas/Caldeira/
│   ├── Facas/Facetas/
│   ├── Veiculos/
│   ├── Personagens/
│   ├── Vestuario/
│   ├── Equipamento/
│   ├── Ambientes/Foz/
│   ├── Interface/
│   └── Partilhados/
├── Source/Fuga/                   código do jogo
│   ├── Core/                      sessão, perfis, gravações e ligação
│   ├── Gameplay/                  regras, cidade, veículos e modos
│   ├── Visuals/                   aparência, cenas e efeitos
│   ├── UI/                        menu, HUD e painéis
│   └── Audio/                     reprodução e mistura
├── Content/Fuga/                  mapas e recursos importados no Unreal
├── Config/                        configuração do jogo e do pacote
├── Tools/                         lançador, atalhos técnicos e importadores
├── Tests/                         testes reutilizáveis
├── Docs/                          decisões e referências aprovadas
└── Builds/FUGA/                    Windows atual, ZIP e soma SHA-256
```

O motor é o Unreal Engine 5.9, já instalado fora do repositório. A divisão entre lógica e apresentação faz sentido dentro de `Source/Fuga`. Manteria o módulo C++ atual. Por exemplo, as regras de condução ficariam em `Gameplay/Veiculos`, a apresentação do carro em `Visuals/Veiculos` e o velocímetro em `UI`.

## 3. Como encontrar um recurso

Começa pelo objeto. Dentro de cada família, cria `Modelos`, `Texturas`, `Audio` e `Animacoes` conforme o material disponível. Guarda os estudos ainda em avaliação numa subpasta `Estudos` da família. Um recurso usado por várias famílias fica uma só vez em `Partilhados`. Mantém créditos e licenças com os originais.

| Família | Originais que hoje estão separados | Destino proposto |
|---|---|---|
| Armas | `Models/Estaleiro`, `SourceArt/Estaleiro`, `SourceAudio/Estaleiro` | `Assets/Armas/Estaleiro` |
| Granadas e utilitários | `Models/Caldeira`, `SourceAudio/Caldeira` | `Assets/Granadas/Caldeira` |
| Facas | `SourceArt/Facetas`, `SourceArt/Facetas02`, `SourceAudio/Facetas` | `Assets/Facas/Facetas`, distinguindo versões |
| Veículos | `Models/Garagem`, `SourceArt/Mare` | `Assets/Veiculos` |
| Personagens | `Models/Pessoas`, `SourceArt/Pessoas` | `Assets/Personagens` |
| Interface | `SourceArt/Menu`, `SourceArt/HUD` | `Assets/Interface` |

O caminho de um original pode mudar quando os respetivos importadores forem atualizados. O jogo continua a carregar os recursos importados através de `/Game/Fuga/…`. Por exemplo, os originais da Caldeira podem ficar juntos em `Assets/Granadas/Caldeira` enquanto o conteúdo importado mantém o caminho `Content/Fuga/Caldeira`.

## 4. Como fazer a transição

1. **Simplificar o arranque.** Criar e testar a entrada para o menu. Confirmar que todas as opções continuam acessíveis. Só depois retirar os atalhos técnicos da raiz e corrigir as referências.
2. **Migrar uma família de cada vez.** Começar pela Caldeira. Atualizar importadores, scripts, créditos e guias no mesmo passo. Confirmar os sete recursos no jogo e testar a Doca 09. O estudo independente em `Tools/Caldeira` tem projeto próprio.
3. **Separar o código gradualmente.** Começar pelo menu e pelo HUD. Atualizar inclusões, testes e scripts que procuram ficheiros diretamente em `Source/Fuga`. Compilar e validar cada grupo antes de avançar.
4. **Manter uma entrega estável.** Testar uma nova versão antes de substituir a pasta `Builds/FUGA/Windows`. Confirmar o conteúdo do ZIP e preservar as preferências. Guardar as referências visuais em `Docs` para sobreviverem à substituição da build.

Na vista diária do editor de código ocultaria `Binaries`, `Build`, `DerivedDataCache`, `Intermediate`, `Saved` e `output`. Neste projeto, `Build` contém registos do Unreal e `Builds` contém a entrega Windows. A pasta `Saved` pode conter perfis. Não a incluiria numa limpeza automática.

## O que já foi feito

Foram retiradas oito builds antigas e o ZIP anterior com a respetiva soma. As duas capturas das versões antigas ficaram em `Docs/Identidade/Ensaio`. O pacote atual, o projeto, os 12 atalhos e a estrutura do código mantiveram-se. O registo técnico da verificação está em `Docs/Orquestracao.md`. A estrutura proposta acima ainda não foi aplicada.
