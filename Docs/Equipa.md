# FUGA · Jogo em rede

## Baía · Windows 0.4.0

Mantém a pasta `Windows` completa. Abre `Fuga.exe`, escolhe **Jogar** e seleciona Ladrão, Polícia ou Civil na tua base. Podes entrar a solo ou indicar o endereço e a porta de uma Baía já em execução. Neste PC, o servidor de desenvolvimento recebe ligações em `127.0.0.1:7777`. Este endereço só funciona na máquina do servidor.

**Home** volta à base. O cofre é local e guarda as recompensas concluídas. O saque que ainda não entregaste fica na cidade. Para os controlos, abre **Esc → Controlos**. No repositório, consulta `Docs/BaiaAberta.md` para a descrição dos perfis e o arranque do servidor.

As instruções de Último Ferry que se seguem estão arquivadas para os testes de treino da versão anterior.

## Último Ferry em rede local · arquivo da versão 0.4

Partilha a pasta Windows completa com os teus amigos. Usem todos a mesma versão para Windows de 64 bits. Extrai a pasta para um local onde possas gravar. Não é preciso instalar o editor. Abre o PowerShell nessa pasta.

## Criar uma partida

O anfitrião joga em Poente e conta para os seis lugares. Para ver o IPv4 da ligação Wi-Fi ou Ethernet, usa `ipconfig`. Partilha o endereço com os amigos da mesma rede. Se o Windows pedir acesso, permite o jogo na rede privada de confiança. O anfitrião precisa de receber UDP na porta escolhida, aqui 17931.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Fuga.ps1 Host -Port 17931 -Nickname Ines
```

## Entrar

Troca o IP de exemplo pelo IPv4 do anfitrião. Escolhe um nome curto, com até 10 letras sem acentos, algarismos, hífen ou sublinhado. O nome é opcional. O número ao lado identifica cada ligação mesmo com nomes repetidos.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Fuga.ps1 Join -Address 192.168.1.23 -Port 17931 -Nickname Rui
```

Sem `-Port`, os dois comandos usam UDP 7777. Para testar duas janelas no mesmo PC, usa `Pair -Port 17931` em vez de Host e Join. Pair só aceita ligações deste PC. Abrir Fuga.exe diretamente mostra o menu. Escolhe Jogar Último Ferry para entrar a solo.

## Jogar e repetir

Mantém Tab premido para veres as equipas, a tua linha marcada com TU e os lugares livres. A partida começa logo, mesmo com vagas. Cada entrada ocupa um lugar na equipa com menos pessoas. Em caso de empate, entra em Poente. Os três jogadores de cada equipa começam separados nas pistas da garagem. A equipa mantém-se até saíres. Uma nova ligação recebe outro número e a vaga disponível nesse momento.

Segue para o câmbio, mantém E dois segundos junto ao cofre e leva a mala ao ferry. Aguenta dois segundos a pé no convés. Usa WASD e o rato, Shift para correr, F para entrar e sair do carro, X para a bagageira, G para largar e V para passar. Podes sair do carro em andamento quando houver espaço livre. Se ninguém assumir o volante, o carro continua por inércia. A ronda dura três minutos. Após o resultado há cinco segundos até à nova contagem de três segundos. Fica na sessão para repetir.

Com seis pessoas, espera por uma vaga e repete Join. Alt+F4 fecha a tua janela. Se o anfitrião sair, a sessão termina e o jogo regressa ao Mostruário e mostra um aviso temporário. Para mudar de anfitrião, fecha o jogo, escolhe quem executa Host e volta a usar Join com o novo IP. Uma quebra abrupta pode demorar até o servidor ou cliente detetar a perda de ligação. Não há migração, contas ou pesquisa de partidas.

## Desenvolvimento

Solo e partidas em rede arrancam sem simulados. A versão de desenvolvimento permite `Solo -Training` para simulação explícita. Só aí P alterna os simulados. O ensaio automático City também os ativa em solo. O argumento do executável `-NoBots` prevalece. Não uses esta build de desenvolvimento como servidor público.
