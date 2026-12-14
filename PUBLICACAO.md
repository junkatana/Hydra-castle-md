# Publicação — 14/12/2026

ROM normal de jogo, sem a opção `TESTE`, com músicas corrigidas em 13/12/2026.
O módulo `main01` aprovado foi mantido.

- Arquivo: `hydra-castle.bin`
- Tamanho: **3.014.656 bytes (2944 KiB)**
- SHA-256: `2c85efc6511ec43e12cb44a9102c04f5b639dcd115d7a3585fba608023b7cf84`
- Checksum do cabeçalho: `81B7`, conferido com os dados da ROM.
- SRAM declarada no cabeçalho.

## Verificações desta publicação

- Build a partir de uma cópia sem `build/`, recompilando gráficos, sons e código.
- Resultado idêntico, byte a byte, à ROM de origem fornecida para publicação.
- Teste de 470 quadros no Genesis Plus GX: título, novo jogo, movimento, pulo e ataque;
  herói vivo, saída de áudio e nenhum erro fatal de vídeo detectado.
- Página do site conferida em português e inglês em navegador Chromium, sem erros JavaScript.
- Download pelo botão do site local conferido pelo SHA-256 da ROM.
- Seleção de arquivos revisada para excluir vídeos, MP3/OGG, backups, logs, caches,
  binários de emuladores e padrões conhecidos de chaves privadas e tokens.

Esta verificação de publicação não repetiu uma partida completa nem um teste em console físico.
Os testes funcionais e o robô do projeto estão em `tools/`; suas gravações e arquivos de trabalho
não são distribuídos.

## Ajustes de empacotamento

A lógica do jogo, os gráficos e o áudio foram preservados. Os scripts de compilação e teste receberam
opções de caminho por ambiente (`SGDK`, `M68K_PREFIX`, `FURNACE` e `MDCORE`).
Os créditos do banco XG foram corrigidos com base na licença MIT da versão exata usada pelo jogo.
Foram adicionados instruções, avisos de licença e regras para excluir arquivos de trabalho.
