# Instalador e versões para os testers

`Shadyport-Setup.exe` é um ficheiro pequeno que cabe numa mensagem de Discord. Descarrega o jogo, cria os atalhos e fica como arranque do jogo. Cada vez que alguém abre o atalho Shadyport, procura uma versão nova, instala-a e abre o jogo. Só é preciso enviar o instalador uma vez a cada pessoa.

## Publicar uma versão

```powershell
.\Tools\Installer\Release.ps1 -Version 0.4.1 -Notes 'O que mudou e o que testar.'
```

O comando muda a versão em `Config/DefaultGame.ini`, empacota, testa uma sala Alpha-Tester com dois processos do jogo empacotado e prepara tudo em `Builds/Release/<versão>`. Sem `-Publish`, nada sai deste PC. Com `-Publish`, envia a versão para o GitHub. Com `-SkipPackage`, aproveita o pacote que já existe, desde que tenha a mesma versão.

A pasta fica com o `Shadyport-Setup.exe`, o zip do jogo, o `latest.json` que o instalador consulta e o `discord.txt`, com a mensagem pronta para a sala.

As versões ficam num repositório público separado, por omissão `johnnyzao/Shadyport-Alpha`. Tem de ser público porque o instalador descarrega sem iniciar sessão. Tem também de ter pelo menos um ficheiro, como um README. O endereço fica gravado no instalador. Se mudares de repositório, todos precisam de um instalador novo.

## O que o instalador faz

- Deixa escolher a pasta. Por omissão usa `%LOCALAPPDATA%\Programs\Shadyport` e não pede permissões de administrador. Se a pasta escolhida já tiver outros ficheiros, cria lá dentro uma pasta `Shadyport`.
- Continua uma transferência interrompida e confirma o SHA-256 antes de instalar.
- Mantém a versão anterior até a nova estar pronta. As definições e o progresso passam para a nova versão.
- Sem Internet, deixa abrir a versão instalada.
- Remove-se em **Definições do Windows → Aplicações**. Apaga o jogo, as definições e o progresso, depois de perguntar.

Cada atualização descarrega o jogo completo. Se dois jogadores tiverem versões diferentes, o jogo recusa a entrada e diz para atualizar os dois. A versão aparece na página **Alpha-Tester**.

O instalador não tem assinatura digital, por isso o Windows pode mostrar o aviso do SmartScreen.

## Testar

`python -B Tests/instalador.py` instala, atualiza e remove um jogo falso com um servidor local. Não toca nos atalhos, no registo nem numa instalação existente. `Tests/AlphaNet.ps1 -Mismatch` confirma o aviso de versões diferentes.
