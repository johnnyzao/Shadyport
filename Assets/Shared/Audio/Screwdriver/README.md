# Estiva · reparação

O MCP ElevenLabs Sound Effects gerou três grupos com o modelo eleven_text_to_sound_v2, influência 0,5 e sem repetição em ciclo. Cada grupo devolveu quatro alternativas por predefinição. O serviço indicou 64 créditos no total. Os MP3 em Originais são os ficheiros recebidos sem conversão.

> Close-up dry foley of a small ratcheting screwdriver tightening a metal bolt inside a car engine bay, crisp metallic click on engagement, short tight ratchet clicks under torque, subtle steel thread friction, dry garage acoustics, no background noise, no music, realistic game SFX

| Original | ID de geração | Duração pedida (s) | Créditos |
| --- | --- | ---: | ---: |
| 01.mp3 | dHOynZGa1xsnCoYim9id | 3,0 | 5 |
| 02.mp3 | ZRwvAtXIOxfMgFOQvRYl | 3,0 | 5 |
| 03.mp3 | xYtdivJHv6kFP7FOnT4F | 3,0 | 5 |
| 04.mp3 | 1GZ2FoRHQFC66XXdYm8p | 3,2 | 5 |
| 05.mp3 | iQ1ZIBNEONxr0W5tvTgF | 3,2 | 5 |
| 06.mp3 | gKjrZm2V228tLTRFVlJg | 3,4 | 6 |
| 07.mp3 | SMuDBRXz8N30BCSTCDVj | 3,4 | 6 |
| 08.mp3 | 3zfFjMDS4U2hl3abDdsL | 3,0 | 5 |
| 09.mp3 | i7yQTvaGmu42AOsORji9 | 3,2 | 5 |
| 10.mp3 | Hbc3t1RWGCa7qQojh38Q | 3,2 | 5 |
| 11.mp3 | 0iexvUEoCEuKu5IxC0UL | 3,4 | 6 |
| 12.mp3 | 23ueWmMCy1e1UmMcJEbG | 3,4 | 6 |

## Montagem

A partir da raiz, correr `python Tools/Audio/render_screwdriver.py` com NumPy, SciPy e SoundFile com suporte MP3. O script usa os ataques e as sequências de dentes de 01, 04, 05 e 11. Cada variante combina cinco excertos em ordens diferentes. O filtro passa-alto a 130 Hz reduz o ruído grave e as entradas e saídas graduais evitam cortes secos. Os intervalos entre gestos ficam livres para o ambiente da partida.

As janelas aos 6 s são 0,96–1,28, 1,45–1,78, 3,00–3,33, 3,92–4,25 e 4,88–5,17 s. A Mareta prolonga cada excerto e os respetivos tempos pelo fator 13/12. Mantêm-se o alvo RMS de 0,044 antes da limitação suave e o teto de 0,86. A releitura de cada WAV verifica formato, duração, energia, início e continuidade dos cinco gestos e silêncio fora deles. A validação técnica não substitui a audição em partida.
