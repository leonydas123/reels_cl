# Ferramentas dos Reels (@leonydassousa)

- `base_3d.mp4`: cena 3D (1080x1920, 30 fps, 16 s) do boneco programando. 0–13 s digitando, 13–16 s comemorando.
- `render3d.c`: raymarcher em C que gera a cena 3D (`gcc -O3 -march=native -ffast-math -fopenmp render3d.c -o r3d -lm`; `./r3d F0 F1 1 > raw RGB24`).
- `overlay2.py`: modelo do Reel "troca de variáveis" (gancho no 1º segundo, painel de código, terminal, CTA "Siga @leonydassousa").
  Lê `list.txt` (concat do ffmpeg apontando para `base_3d.mp4`), corta 4,5 s–14,5 s e grava `dica.tmp.mp4`.

## Aprendizados (dados do Metricool)
- O Reel que bombou (2.117 views) teve só 21,7% de saída nos 3 primeiros segundos; os outros, 45–70%.
- Gancho visível já no frame 0, vídeo de 8–12 s, dica útil para salvar.

## Fluxo de publicação
1. Vídeo vai para `videos/` neste repositório (público).
2. Link: `https://raw.githubusercontent.com/leonydas123/reels_cl/main/videos/ARQUIVO.mp4`
3. Agendar no Metricool (brand 8789839, Instagram, REEL, isAiGenerated=true) somente após o "ok" do Leonydas.
