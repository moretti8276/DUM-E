<div align="center">

# DUM-E

**Braço robótico didático para separação de peças por cor**

![Raspberry Pi Pico](https://img.shields.io/badge/Raspberry_Pi_Pico-RP2040-7138AA)
![Interface](https://img.shields.io/badge/Interface-Web_Serial-008B9A)
![Montagem](https://img.shields.io/badge/Montagem-STEP-7138AA)

[English version](README_EN.md)

<img src="assets/prototipo.jpeg" alt="Protótipo DUM-E com ventosa e bandejas de peças coloridas" width="440">

</div>

## Do sensor à bandeja

O DUM-E foi desenvolvido como TCC do curso Técnico em Automação Industrial da Etec Prof.ª Ilza Nascimento Pintus, em São José dos Campos, SP. O protótipo combina estrutura impressa em 3D, leitura de cor e coleta por sucção para separar peças de PLA vermelhas, verdes e azuis.

1. Coloque uma peça na estação de leitura. O **TCS34725** mede os canais vermelho, verde, azul e claro.
2. O **Raspberry Pi Pico** envia as leituras ao computador por USB. A **dashboard V10** classifica a cor com referências de calibração e escolhe o destino.
3. O Pico aciona os quatro servos pelo **PCA9685** e comanda a bomba e a válvula. A ventosa recolhe a peça, o braço a leva à caixa da cor correspondente e retorna à posição configurada.

## Arquivos do projeto

| Pasta | Conteúdo |
| --- | --- |
| [Firmware](firmware/) | Sketch Arduino original de 04/12/2026 e instruções de compilação |
| [Dashboard](dashboard/) | Painel HTML original V10 e instruções de conexão |
| [CAD](CAD/) | Arquivo STEP de montagem fornecido pela equipe |
| [Hardware](hardware/) | Esquema elétrico fornecido, com cinco servos na ilustração |
| [Documentação](documentation/) | [Artigo com e-mails removidos](documentation/TCC-DUM-E.pdf) e [comparação das revisões](documentation/REVISOES.md) |
| [Galeria](assets/) | Fotografia do protótipo e vistas do CAD |

## Montagem e operação

Abra o [STEP](CAD/projeto_de_montagem.step.zip) no seu programa de CAD para explorar a montagem. Use a [comparação das revisões](documentation/REVISOES.md) para conferir as diferenças de canais, relés e iluminação antes de usar o esquema original como referência.

Compile o [firmware](firmware/) para o Pico e abra o [painel](dashboard/DUM-E_Dashboard_V10.html) no Chrome ou Edge. Conecte o Pico por um cabo USB de dados. Calibre a estação vazia e as três cores, ensine as posições e confira os movimentos manualmente antes de executar uma rota automática. Mantenha o computador conectado durante a separação.

| Vista da estação de coleta | Vista das caixas de destino |
| --- | --- |
| ![Vista CAD 1](assets/cad_vista_01.jpeg) | ![Vista CAD 2](assets/cad_vista_02.jpeg) |

## Equipe

Felipe Batista Moretti de Oliveira · Gabriel Paulo Ramos de Oliveira · João Ricardo Fidelis dos Santos · Kenedy Sales dos Santos · Yago Xavier Bueno dos Reis

**Orientação** · Simone Aparecida Alves Pinto

Extraia o ZIP do CAD para abrir o STEP no seu programa de modelagem.
