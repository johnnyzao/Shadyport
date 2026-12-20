# MedicKit · 01 Costelas

A proposta escolhida usa cinco segundos a 60 Hz. O gesto fica em três blocos de 301 poses com o fotograma final incluído, para repouso, corrida e sprint. A leitura por fase normalizada permite estender o mesmo gesto para 5,5 segundos.

## Reproduzir

Na raiz do projeto, com Node.js, Playwright e Google Chrome instalados, executar `node Tools/Atelier/BakeMedicKit.cjs --check`. Sem `--check`, o comando escreve `Content/Shadyport/Motion/MedicKit.bin`. O script usa os recursos locais de `.runtime/previews/gesto-11/`, incluindo o mesmo Ladrão da preview, sem abrir o Unreal nem consultar serviços externos.

O ficheiro `medkit.js` é o módulo da preview aprovada. O gravador avalia apenas os modelos e as funções de pose no Chrome. Usa sempre `sample(0, mode, t)`. A animação de referência editável do Clay está em `MedicKit.usda` e a tabela de poses projetadas em `clay.json`. A pré-visualização resolve os contactos sobre a pele depois da mistura com os ciclos de `gasp.json`, extraídos de `LocomocaoGASP.bin` para o Ladrão. A pose de referência de SK_Ladrao está em `reference.json`. O GLB em `props/` é a versão exata do estojo usada no estudo.

O formato PSTB está descrito no início de `BakeMedicKit.cjs`. Os eixos passam de Three.js para Unreal por (X, Z, Y), em centímetros. A reflexão X do estojo e da tampa fica na geometria importada. A tampa roda na dobradiça local (0, −9,5, 2,5) cm. O invólucro acompanha a compressa com o mesmo pivô. As rotações de coluna, pescoço e cabeça são deltas locais aplicados à direita. Todas as outras rotações gravadas são locais absolutas.

O gravador recompõe ossos e adereços com os valores de precisão simples e verifica tempos e visibilidade. Esta verificação mede a fidelidade do ficheiro à proposta. A anatomia, os contactos em movimento e as transições no Unreal exigem ensaios próprios.
