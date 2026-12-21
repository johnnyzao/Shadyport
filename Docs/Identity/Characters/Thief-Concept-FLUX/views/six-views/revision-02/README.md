# Ladrão · revisão 02 em avaliação

[Seis vistas](thief-02.png) · [Cabeças](faces.png) · [PNG em ZIP](Thief-02.zip)

A base é [a folha aprovada para correção](../adjust-7-0.43.png). O FLUX.1-schnell Q3_K_S local em CUDA gerou regiões da folha com máscaras. A composição conserva o rosto frontal original, verificado por comparação de píxeis na caixa (88,10)–(199,154). O guia usa o mesmo perfil invertido para o lado oposto e ajusta o cobre e as bainhas. As costas usam as pernas da primeira passagem, sem bordado. O acabamento usa apenas as áreas das mangas da última passagem.

## Repetir em PowerShell 7 a partir desta pasta

Usar a [instalação local](../../LOCAL.md). Numa cópia sem os renders de saída, executar os scripts de montagem em processos separados para carregar as classes uma vez. Os argumentos de generate.ps1 indicam semente, força, passos e nome do guia. O script contém o prompt, Euler, CFG 1 e as máscaras para 1728 × 704.

```powershell
pwsh -File base.ps1
./generate.ps1 7 0.52 10 base
pwsh -File uniform.ps1
./generate.ps1 7 0.45 11 uniform
pwsh -File fabric.ps1
pwsh -File shoulders.ps1
./generate.ps1 19 0.62 9 shoulders
./finish.ps1
```

As restantes hipóteses foram descartadas por letras nas mangas (base 7, uniforme 58), alça perdida (volume 23), texto junto aos pés (volume 41), detalhes incoerentes na bolsa (base 23) ou manchas nas mangas (tecido 11). O nome indica a força. Passos respetivos 10, 10, 9, 10, 9 e 7. Volume usa volume.ps1 e tecido usa fabric.ps1.

O saco fica oculto de frente e em três quartos frontal. A rotação dos troncos melhorou, mas os pés e a bacia rodam menos. A gola, as costuras, o nó e os ténis ainda variam ligeiramente. Os rostos laterais são aproximações. A aguardar avaliação do jogador antes do 3D.
