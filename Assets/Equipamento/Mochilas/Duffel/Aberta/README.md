# Duffel de abrir

Mala às costas com tampa, usada ao apanhar dinheiro. `aberta.py` corta a tampa de `../Duffel.blend` pelo fecho desenhado, sem alterar o original. Fechada, é igual à `SM_Duffel`.

- `SM_Duffel_Open`: corpo com a boca, o forro e os dentes do fecho.
- `SM_Duffel_Lid`: tampa e pegas, com o pivô na dobra do lado dos bolsos. Abre 125° para fora, longe das costas.

Reconstruir, a partir da raiz: `blender -b --factory-startup --python-exit-code 1 -P Assets/Equipamento/Mochilas/Duffel/Aberta/aberta.py`. O script mostra a dobra e a boca em cm. Se mudarem, atualiza `UShadyportDuffelPart::Unzip` e `Mouth` em `ShadyportWearPack.cpp` (no Unreal, o Y troca de sinal).

Importar: `import_aberta.py` pelo editor, com `-RenderOffscreen -ExecutePythonScript=`. Usa os materiais de `/Game/Shadyport/Equipamento/Saco`.

O movimento é gravado por `node Tools/Atelier/BakeDinheiro.cjs`. Se os tempos mudarem, atualiza `ShadyportCashCadence.h`.
