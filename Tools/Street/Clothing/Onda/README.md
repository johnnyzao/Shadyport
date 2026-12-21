# Onda · acessório facial do Vestuário

![Conceito aprovado](concept.png)

A Onda ocupa o lugar da máscara de tecido e pode ser combinada com o casaco. O jogo só mostra a opção quando encontra as duas malhas locais. O relevo simplificado e os materiais de prova foram aprovados no Vestuário. A peça não está equipada em partida.

## Reconstrução local

O repositório público inclui a receita, o conceito, a integração e os testes. Não inclui os corpos, malhas derivadas ou pacotes licenciados. Consulta [Rua](../../../../Assets/Characters/Models/Street/README.md) e o [ajuste de roupa](../HANDOFF.md). Usa Blender 4.5 no PATH, Python 3.13 com NumPy, SciPy e trimesh 5.2.0. São necessários SK_Rua_F.fbx e SK_Rua_M.fbx em Assets/Characters/Models/Street/fbx/.

Na raiz, executa o comando seguinte para gerar os dois tamanhos numa pasta nova em output/, reabrir os FBX e verificar os contactos estáticos.

```powershell
python Tools/Street/Clothing/Onda/build.py
```

Para instalar, confirma que já tens os corpos Rua, a máscara original, o casaco e M_RuaFit no Unreal 5.9. Com o projeto compilado em Development, a opção --install repete a construção e grava apenas os recursos locais da Onda em /Game/Shadyport/Pessoas/Rua/Clothing/Onda. Substitui as malhas homónimas e reutiliza materiais existentes. Segue a coordenação de edição do projeto.

```powershell
python Tools/Street/Clothing/Onda/build.py --install
python Tools/RunTest.py -n 1 -- Tests/StreetWardrobe.ps1
```

Confirma ONDA PASS True no ue.log e verifica as [capturas da Onda](../../../../Skills/shadyport-wardrobe/references/proof.md). O teste do conjunto anterior também pode passar sem a Onda instalada. Na referência aprovada foram 47 passos no Vestuário. A reconstrução em Blender tem 10 028 triângulos por tamanho e passou 35 combinações femininas e 40 masculinas sem interseção com o corpo na pose de ligação. A medição exclui cabelo separado e animação.
