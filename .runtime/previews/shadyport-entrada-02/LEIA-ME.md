# Shadyport · Entrada e fontes 02

Abre o `index.html` no Chrome de desktop. É um estudo: o jogo continua com a entrada e as fontes atuais.

- **Entradas:** Duelo, Mala, Tambor, Cortina e Arsenal, em vídeo de 1280 × 720 a 60 fps, sem som. A série 01 fica à parte para comparar.
- **Fontes:** cinco conjuntos e o atual, aplicados a Partida, Menu, Loja e Alfabeto. Os valores são exemplos.
- **Teclas:** setas mudam de proposta, Espaço pausa, R repete, E liga a espera longa, F expande.

## Voltar a gravar

As entradas foram feitas no Blender 4.5 (Eevee), não no Unreal. Usam o Lookout do menu e as armas de `Assets/Armas/Estaleiro/Modelos`. As notas, as balas, a mala, o tambor e a moeda são modeladas pelo próprio script. Na raiz do FUGA:

    python .runtime/previews/shadyport-entrada-02/fonte/preparar.py <pasta de trabalho>
    blender -b -P .runtime/previews/shadyport-entrada-02/fonte/entradas.py -- <pasta de trabalho absoluta> duelo <destino absoluto>

O `preparar.py` requer fontTools e Pillow e usa as letras da série 01.

Falta validar no Unreal: gravar a entrada escolhida no motor, ligá-la ao progresso real do carregamento e fazer o som.

## Fontes

Archivo Black, Barlow, Barlow Condensed, Bricolage Grotesque, Rethink Sans e Geist têm licença SIL OFL 1.1, incluída em `fontes/`.
