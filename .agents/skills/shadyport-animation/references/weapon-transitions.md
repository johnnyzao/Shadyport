# Transições de arma

Consulta os tempos, exceções e testes na [regra de transição](../../../../Docs/Rules/Animation.md#transição-obrigatória-entre-a-arma-e-a-animação). Aplica o protocolo de entrada e saída sem importar o movimento central de outro gesto.

Traça no mesmo relógio a ocupação de cada mão, a visibilidade e fixação da arma e do objeto, a fase do gesto, o efeito de jogo e os eventos sonoros aplicáveis.

- Nos consumíveis, verifica no código em vigor como se relacionam `HasBeats`, `GestureBeat`, `HandProgress` e `ShotCancels`. Distingue um disparo que cancela o uso de um que permite retomá-lo.
- Inspeciona o último instante com a arma na mão, o primeiro com o objeto, a libertação, a ida ao coldre e o regresso ao porte. Procura um fotograma de dupla ocupação, suspensão, desaparecimento ou salto.
- Interrompe antes, durante e depois do contacto. Confirma o regresso imediato da arma no disparo, o novo guardar se houver retoma e a aplicação única do efeito quando devido. Compara dono e observador no mesmo evento.
