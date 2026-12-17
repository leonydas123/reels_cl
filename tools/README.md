# Ferramentas dos Reels (@leonydassousa)

- `base_3d.mp4`: cena 3D (1080x1920, 30 fps, 16 s) do boneco programando. 0–13 s digitando, 13–16 s comemorando.
- `render3d.c`: raymarcher em C que gera a cena 3D (`gcc -O3 -march=native -ffast-math -fopenmp render3d.c -o r3d -lm`; `./r3d F0 F1 1 > raw RGB24`).
- `overlay2.py`: modelo do Reel "troca de variáveis" (gancho no 1º segundo, painel de código, terminal, CTA "Siga @leonydassousa").
  Lê `list.txt` (concat do ffmpeg apontando para `base_3d.mp4`), corta 4,5 s–14,5 s e grava `dica.tmp.mp4`.

## Aprendizados (dados do Metricool)
- O Reel que bombou (2.117 views) teve só 21,7% de saída nos 3 primeiros segundos; os outros, 45–70%.
- Gancho visível já no frame 0, vídeo de 8–12 s, dica útil para salvar.

## Área segura dos Reels (obrigatório)
No Reel "troca de variáveis" (`overlay2.py`), a interface do Instagram cobriu o gancho, o terminal e o CTA.
Em 1080x1920, deixe **todo texto** dentro de x 70–910 e y 260–1560:
- topo ~250 px: header "Reels"/"Amigos" e barra de status;
- base ~400 px (y > 1600): usuário, "Conteúdo de IA" e legenda;
- direita ~170 px a partir de y 1150: botões de curtir/comentar/compartilhar/salvar;
- ~50 px de cada lado são cortados em telas altas.
Use `overlay_fstring.py` (ou `overlay_enumerate.py`) como modelo (já segue esse layout e desce a cena 3D com `SHIFT`).
Antes do render final, confira os frames com essas áreas desenhadas por cima.

## Fluxo de publicação
1. Vídeo vai para `videos/` neste repositório (público).
2. Link: `https://raw.githubusercontent.com/leonydas123/reels_cl/main/videos/ARQUIVO.mp4`
3. Agendar no Metricool (brand 8789839, Instagram, REEL, isAiGenerated=true) no melhor horário dos próximos 3 dias.
   Desde 17/12/2026 o Leonydas autorizou agendar sem pedir "ok"; ele é avisado depois, com o link do planejador para editar ou cancelar.
