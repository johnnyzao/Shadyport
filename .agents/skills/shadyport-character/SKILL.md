---
name: shadyport-character
description: Criar ou integrar uma personagem jogável completa no Shadyport, masculina ou feminina, das referências locais e da base Humanoit ao Blender, Vestuário e partidas no Unreal. Para opções independentes numa personagem existente usa shadyport-customization.
---

# Personagens do Shadyport

Começa na raiz com Shadyport.uproject. Lê AGENTS.md, as regras das áreas envolvidas e Assets/Characters/Models/Street/README.md. Consulta EvelynMercer.json como exemplo de identidade. Distingue criação, revisão de uma cópia e integração de um modelo aprovado. Retoma na primeira fase em falta. Respeita a última aprovação, o âmbito e as janelas abertas.

## Preparar a execução

Procura primeiro a identidade, as referências e as versões existentes. Usa o nome civil, a alcunha e um ID persistente independente da aparência. Conserva campos desconhecidos de uma identidade existente. Não inventes história. Para uma personagem nova verifica colisões também no catálogo. Executa a partir da raiz com Python e Pillow. Exemplo para uma base masculina, substituindo os valores pelos da tarefa.

~~~powershell
$tools = '.agents/skills/shadyport-character/scripts'
python "$tools/character.py" init male-01 --id TestMale --name "Test Male" --rig M --refs $refs
~~~

Usa F ou M conforme o esqueleto de destino e acrescenta --alias se aplicável. A pasta de referências deve conter apenas as imagens da comparação, uma por vista, com nomes distintos. Omitir --refs permite testar a conversão sem comparação. A ficha output/male-01/job.json regista os hashes, as dimensões e a disponibilidade local do rig. Preenche approvals e evidence apenas com decisões e provas reais. Mantém versões permanentes em armazenamento privado autorizado. Não publiques as fichas locais com caminhos pessoais.

## Produzir e comparar

1. Antes de criar ou adaptar 3D aplica shadyport-graphics e a rota de Assets.md. Usa nano-banana-blender-pbr para o conceito e as três passagens quando aplicável. Para autorização de direção artística e preview segue Previews.md, incluindo Astra 6.3 low e Chrome de desktop. Não submetas referências a fornecedores nem gastes créditos por iniciativa própria. Aplica a confirmação Tripo a cada operação.
2. No MCP Humanoit lê humanoit://guide. Se necessário emparelha de forma transitória sem gravar o código. Chama humanoit_inspect antes de humanoit_wizard_poll com o wizardId da sessão atual e lê humanoit://wizard. Confirma o editor, o perfil e as sete vistas pela função indicada no wizard. Não confundas sete ficheiros com sete ângulos corretos. Preserva as aprovações do assistente. Trabalha numa cópia, por corpo, cabeça e cabelo. Mantém roupa e equipamento separados.
3. Abre lado a lado as imagens originais e as capturas correspondentes. Com os mesmos nomes de vista executa a verificação abaixo. Lê pairs.json e inspeciona cada par à escala normal e em detalhe. O comando deteta vistas em falta, originais alterados e cópias idênticas. Não mede semelhança artística. Repete numa nova execução para cada revisão, preservando a anterior.
4. Consulta [a receita da Raven](references/raven.md) para cabelo, materiais, exportação e provas no motor. Aplica apenas os detalhes compatíveis com o conceito atual. Para opções removíveis passa ID, base limpa, UV e aparência aprovada a [shadyport-customization](../shadyport-customization/SKILL.md). Para roupa e acessórios usa [shadyport-wardrobe](../shadyport-wardrobe/SKILL.md).

~~~powershell
python "$tools/character.py" compare male-01 $capturas
~~~

## Integrar quando pedido

Segue Bulk antes da escrita no jogo. Mantém a identidade separada do campo de sexo, preserva os IDs existentes, perfis, bots, replicação e substituição quando faltam recursos. Testa o retrato, a vista de rosto, o ciclo guardar e reabrir e a mesma seleção em partida. Confirma o equipamento em movimento. Verifica idiomas, catálogo e testes da área. Se a entrega for apenas um modelo, regista o que falta até à integração.

Reporta separadamente as provas observadas, a aprovação visual, a disponibilidade local e a possibilidade de distribuição. A montagem privada da Raven no Editor não autoriza empacotar derivados. Não publiques assets privados no repositório.
