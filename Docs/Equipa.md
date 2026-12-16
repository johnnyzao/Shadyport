# Shadyport · Jogo em rede

## Baía · Windows 0.4.0

Mantém a pasta `Windows` completa. Abre `Shadyport.exe`, escolhe **Jogar** e seleciona Ladrão, Polícia ou Civil na tua base. Podes entrar a solo ou indicar o endereço e a porta de uma Baía já em execução. Neste PC, o servidor de desenvolvimento recebe ligações em `127.0.0.1:7777`. Este endereço só funciona na máquina do servidor.

**Home** volta à base. O cofre é local e guarda as recompensas concluídas. O saque que ainda não entregaste fica na cidade. Para os controlos, abre **Esc → Controlos**. No repositório, consulta `Docs/BaiaAberta.md` para a descrição dos perfis e o arranque do servidor.

## Alpha-Tester

Duelo no Pátio da Foz para testar combate. Cada jogador entra com as sete armas, colete cheio, quatro placas, quatro ligaduras e um kit médico, e recebe tudo de novo em cada regresso. Os dois primeiros ficam em lados opostos. A sala aceita até quatro jogadores, sem bots. O cofre e a base não são lidos nem alterados.

1. Os dois instalam o jogo com o `Shadyport-Setup.exe` e abrem-no pelo atalho, que o mantém atualizado. As versões têm de ser iguais. O número aparece na página **Alpha-Tester**.
2. Quem cria a sala escolhe **Alpha-Tester → Criar sala**. O endereço aparece no canto superior esquerdo enquanto estiver sozinho. Na primeira vez, permite o jogo na firewall do Windows, em redes privadas.
3. O outro escolhe **Alpha-Tester**, escreve ou cola o endereço e escolhe **Entrar na sala**. O jogo guarda o endereço para a vez seguinte.
4. **Home** sai da sala. Quando sai quem a criou, a sala fecha para todos.

Em casas diferentes, instalem os dois uma rede privada, como o Tailscale, e usem o endereço `100.x.x.x` de quem cria a sala. Se existir, é esse que o jogo mostra. Não é preciso abrir portas no router. A sala não tem palavra-passe, por isso não exponhas a porta UDP 7777 à Internet.

Pela linha de comandos, usa `Tools/Shadyport.ps1 Host -Alpha`, `Join -Alpha -Address 100.64.0.10` ou `Pair -Alpha` para abrir duas janelas neste PC. Na pasta `Windows` do pacote, o script é `Shadyport.ps1`. O ensaio automático com dois processos é `Tests/AlphaNet.ps1`.

Limites: quem cria a sala joga sem atraso e tem essa vantagem. Os disparos não compensam a latência do outro jogador. Não há rondas, marcador nem lista de salas.
