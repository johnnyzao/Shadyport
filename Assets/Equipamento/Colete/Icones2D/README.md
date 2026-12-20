# Colete 2D

O jogador forneceu o único desenho em 20/12/2026. O inventário e o indicador de utilização usam T_Vest. A loja e o menu K usam cartões Sombra segundo ShadyportFieldGrid::Describe. Os quatro níveis de Kevlar usam 1, 2, 3 e 5 (incomum, raro, épico e lendário). O ID antigo 6 fica reservado. As bases antigas convertem o colete comum em incomum e guardam na reserva a carga que exceder a capacidade. A cor muda apenas no fundo.

Para reproduzir, executa `python Assets/Equipamento/Colete/Icones2D/gerar_cartoes.py` na raiz e importa com `Tools/import_vest_pictures.py` no UnrealEditor-Cmd através de Tools/Testar.py. A pasta de destino é /Game/Shadyport/Equipamento/Colete.
