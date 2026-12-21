# Monta o Ficha.mp4 do jogo (1280x1200): os sete planos aprovados em cima e, em baixo, o passe de coordenadas da
# caixa do nome (stmap.py) em seis painéis pequenos (ver abaixo). Sem o plano 8, que passa a ser o Tambor.
# Passo 1 (python): python assemble_film.py frames <planos> <stmap> <pasta_frames>
# Passo 2 (blender): blender -b --python assemble_film.py -- encode <pasta_frames> <Ficha.mp4>
import sys, os
IDS = ['chegada', 'detalhe', 'visual', 'nome', 'frente', 'perfil', 'saida']
# Painéis de 426x240 (1/3 da imagem) em 2 linhas x 3 colunas, pré-multiplicados pela cobertura:
#   [u grosseiro | v | cobertura] / [onda 1 | onda 2 | cinzento 50%]. As ondas são triangulares, com 8 períodos e em quadratura:
#   há sempre uma na zona linear, e o u grosseiro só tem de acertar no período.
PW, PH, TOP = 426, 240, 720
def tri(x): x = x % 1; return 1-np.abs(2*x-1)
if 'bpy' not in sys.modules and sys.argv[1] == 'frames':
    import cv2, numpy as np
    src, st, out = sys.argv[2:5]; os.makedirs(out, exist_ok=True)
    lin = lambda x: np.where(x <= .04045, x/12.92, ((x+.055)/1.055)**2.4)
    g = lambda x: np.repeat((np.clip(x, 0, 1)*255+.5).astype(np.uint8)[..., None], 3, 2)
    f = 0
    for i in IDS:
        cap = cv2.VideoCapture(os.path.join(src, i+'.mp4'))
        while True:
            ok, film = cap.read()
            if not ok: break
            f += 1; frame = np.zeros((TOP+2*PH, 1280, 3), np.uint8); frame[:TOP] = film
            frame[TOP+PH:, 2*PW:] = 128   # cinzento de referência: o jogo vê se o leitor já descodificou o sRGB
            p = os.path.join(st, '%04d.png' % f)
            if os.path.exists(p):
                s = lin(cv2.imread(p, -1)[..., ::-1].astype(np.float64)/65535)
                s = cv2.resize(s, (PW, PH), interpolation=cv2.INTER_AREA)
                cov = s[..., 2]; k = np.maximum(cov, 1e-4); u = np.clip(s[..., 0]/k, 0, 1); v = np.clip(s[..., 1]/k, 0, 1)
                pm = lambda x: cov*(.1+.8*x)
                for j, x in enumerate((pm(u), pm(v), cov)): frame[TOP:TOP+PH, j*PW:(j+1)*PW] = g(x)
                for j, x in enumerate((pm(tri(u*8)), pm(tri(u*8+.25)))): frame[TOP+PH:, j*PW:(j+1)*PW] = g(x)
            cv2.imwrite(os.path.join(out, '%04d.png' % f), frame)
    print('FRAMES', f)
else:
    import bpy
    a = sys.argv[sys.argv.index('--')+1:]; src, out = a[1], a[2]
    sc = bpy.context.scene; sc.render.fps = 24; sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 1280, 1200, 100
    sc.view_settings.view_transform = 'Standard'; sc.view_settings.look = 'None'
    files = sorted(x for x in os.listdir(src) if x.endswith('.png'))
    se = sc.sequence_editor_create(); st = se.strips.new_image('f', os.path.join(src, files[0]), 1, 1)
    for x in files[1:]: st.elements.append(x)
    st.colorspace_settings.name = 'sRGB'
    sc.frame_start, sc.frame_end = 1, len(files)
    r = sc.render; r.image_settings.file_format = 'FFMPEG'; r.ffmpeg.format = 'MPEG4'; r.ffmpeg.codec = 'H264'
    r.ffmpeg.constant_rate_factor = 'PERC_LOSSLESS'; r.ffmpeg.ffmpeg_preset = 'GOOD'; r.ffmpeg.gopsize = 12; r.ffmpeg.audio_codec = 'NONE'
    r.filepath = out; bpy.ops.render.render(animation=True); print('ENCODED', len(files))
