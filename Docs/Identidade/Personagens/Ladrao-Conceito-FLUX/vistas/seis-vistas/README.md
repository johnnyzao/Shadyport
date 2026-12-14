# Ladrão · seis vistas para revisão

O jogador escolheu o rosto da esquerda de [local-par-23](../local-par-23.png), a roupa do [perfil](../rotacao-7-perfil-escolhido.png) e dos [três quartos traseiros](../rotacao-7-costas-escolhidas.png), com a faixa estreita de [local-trio-41](../local-trio-41.png). O lenço está em repouso. As direções dos perfis indicam para onde aponta o nariz na imagem.

## Reprodução

Usar PowerShell 7 na pasta deste ficheiro e a [instalação local](../LOCAL.md). Os PNG guide, pose, final e ajuste sem número são montagens de condicionamento, não renders. Os scripts homónimos reconstroem as montagens a partir dos PNG da pasta superior. Usam ainda local-rosto-23 para ângulos da cabeça e local-seis-58 para o perfil voltado à direita. O rosto frontal é colocado diretamente no guia e protegido durante a difusão por uma máscara. O FLUX reconstrói os restantes ângulos por aproximação.

FLUX.1-schnell Q3_K_S, CUDA, Euler, CFG 1, 1728 × 704. O nome de cada render contém a montagem, a semente e a força. O prompt está em flux.ps1. Os comandos preservam renders existentes.

```powershell
./flux.ps1 23 0.52 9 guide
./flux.ps1 41 0.41 11 guide
./flux.ps1 58 0.48 10 pose
./flux.ps1 7 0.43 11 pose
./flux.ps1 7 0.43 11 final
./flux.ps1 31 0.45 10 final
./flux.ps1 7 0.43 11 ajuste
```

## Triagem

- guide 23 e 41 deixam as mãos nos bolsos, uma bolsa lateral extra e manchas no fundo.
- pose 58 altera o lenço e a cor do cabelo. Pose 7 acrescenta um capuz.
- final 31 deixa um reflexo na frente e roda a cabeça de costas. Final 7 aproxima o rosto e o blusão, mas omite a alça nos perfis e o nó na nuca.
- [Ajuste 7](ajuste-7-0.43.png) é a seleção para revisão. Mostra o rosto protegido, a faixa estreita, a alça nos perfis e o nó de costas. O cabelo fica mais vermelho fora da frente, os emblemas variam e surgem bordados nas pernas na vista 5. A bolsa ficou pequena. O tronco roda pouco nas vistas 2 e 6 e os braços ficam próximos do corpo.

Para extrair novamente os seis PNG sem redimensionar, executar `./separar.ps1 ajuste-7-0.43.png`. O [ZIP](Ladrao-seis-vistas.zip) inclui a folha e os seis recortes. Aguardar aprovação do jogador antes do 3D.

[Revisão 02 com saco maior, cabelo cobre e bainhas corrigidas](revisao-02/README.md) em avaliação.
