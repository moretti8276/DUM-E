# Revisões do DUM-E / DUM-E revisions

| Tema / Topic | Artigo / Paper | Roteiro atualizado ou código de 04/12 / Updated script or Dec 4 source |
| --- | --- | --- |
| Servos / Servos | Cinco atuadores nos canais 0–4, com par espelhado (§3.3–3.4). / Five actuators on channels 0–4, including a mirrored pair. | Quatro servos independentes nos canais 0–3. O roteiro lista DS3240MG, MG996R, MG995 e MG90S (p. 11). / Four independent servos on channels 0–3. |
| Destinos / Destinations | Quatro vagas por cor (§2.7). / Four slots per color. | Três caixas, uma por cor, com quantidade configurável no painel (roteiro, pp. 6 e 11). / Three color bins with configurable quantities. |
| Relés / Relays | Bomba COM/NC e válvula COM/NO (§3.4). / Pump COM/NC and valve COM/NO. | O sketch configura ambos como NO. Confira os contatos e a polaridade do módulo na montagem física. / The sketch configures both as NO. Check contacts and polarity on the actual relay module. |
| Iluminação do sensor / Sensor lighting | GP8 ausente na tabela de pinagem (§3.4). / GP8 is absent from the pinout table. | O sketch usa GP8 para controle do LED. Os pares GP0/GP1 e GP6/GP7 continuam atribuídos ao PCA9685 e ao TCS34725. / The sketch uses GP8 for LED control. GP0/GP1 and GP6/GP7 remain assigned to the PCA9685 and TCS34725. |

O esquema fornecido mostra cinco servos. O artigo e o roteiro registram R$ 885,10 em materiais e estimam 15 segundos por ciclo. A documentação distingue compilação e simulação da validação integrada de bancada, que estava pendente.

The supplied diagram shows five servos. The paper and presentation script report BRL 885.10 in materials and estimate a 15-second cycle. The documented build and simulation checks are distinct from integrated bench validation, which was pending.

## Origem dos arquivos / File provenance

O firmware veio de `pico_home_pontos ultima versao do claude.ino` e foi renomeado para corresponder à pasta do sketch Arduino. A dashboard é `DUM-E_Dashboard_V10.html`. Ambos são arquivos locais de 04/12/2026 e foram preservados byte a byte. A montagem STEP e as imagens vieram dos anexos da conversa. A cópia do artigo remove contatos por e-mail, links de e-mail e metadados descritivos. O roteiro serviu de referência para esta comparação.

The firmware source was renamed to match its Arduino sketch folder. The V10 dashboard and firmware are byte-for-byte copies of the December 4 local files. The STEP assembly and images came from the conversation attachments. The paper copy removes email contacts, email links, and descriptive metadata. The presentation script was used as a comparison source.
