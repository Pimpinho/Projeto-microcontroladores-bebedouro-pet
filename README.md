# Projeto-microcontroladores-bebedouro-pet

Protótipo de bebedouro para cães que resfria a água e a mantém numa temperatura escolhida (padrão 20 °C). O objetivo é dar mais conforto térmico ao animal em dias quentes. Projeto 2 da disciplina Microcontroladores e Aplicações (IC/UFAL).

## Princípio de funcionamento

Uma pastilha Peltier resfria a água. O lado frio tem um dissipador com aletas em contato com a água. O lado quente tem um dissipador com ventoinha. Uma bomba de aquário circula a água pelo lado frio. Um sensor DS18B20 à prova d'água mede a temperatura. O Arduino calcula a potência com um controlador PI e aciona a Peltier por PWM através de um MOSFET. Um LCD 16x2 mostra a temperatura atual, a desejada e a ação (Resfriando, Mantendo, Desligado ou FALHA SENSOR).

## Esquemático

![Esquemático do circuito](Esquem%C3%A1tico%20Bebedouro%20PET.jpeg)

O esquemático foi feito no Tinkercad, com componentes substitutos: o buzzer piezo representa a Peltier, o motor de vibração representa a bomba de aquário e o sensor TMP representa o DS18B20.

## Componentes

- Arduino Uno
- Pastilha Peltier TEC1-12706 (12 V, ~5 A)
- MOSFET IRLZ44N (logic-level)
- Fonte ATX 12 V (Peltier e ventoinha)
- Fonte 3,3 V (bomba de aquário)
- Sensor DS18B20 à prova d'água
- LCD 16x2 (HD44780, modo 4 bits) e potenciômetro de 10 kΩ (contraste)
- Dois dissipadores com aletas (lado frio e lado quente) e ventoinha 12 V
- Bomba de água de aquário
- Pasta térmica
- Resistores: 220 Ω (gate), 10 kΩ (gate ao GND), 4,7 kΩ (pull-up do DS18B20)

## Ligações principais

| Arduino | Componente |
|---|---|
| D9 | 220 Ω → gate do IRLZ44N (10 kΩ do gate ao GND) |
| D7 | Dados do DS18B20 (fio amarelo), 4,7 kΩ para o 5 V |
| D12 | LCD RS |
| D11 | LCD E |
| D5, D4, D3, D2 | LCD D4, D5, D6, D7 |
| 5 V / GND | LCD, potenciômetro, DS18B20 |

Potência: +12 V → Peltier (+); Peltier (−) → Drain; Source → GND da fonte de 12 V. O GND da fonte de 12 V é ligado ao GND do Arduino (terra comum).

Sensor: vermelho → 5 V, preto → GND, amarelo → D7.

## Funcionamento do código

O código está em [controle-PI-display-LCD/controle-PI-display-LCD.ino](controle-PI-display-LCD/controle-PI-display-LCD.ino).

- **Bibliotecas:** `OneWire`, `DallasTemperature` e `LiquidCrystal`.
- **Ciclo:** a cada ~1 s o Arduino lê a temperatura, calcula o PWM, atualiza o LCD e envia os dados pela serial.
- **Controle PI:** o erro é a temperatura medida menos a desejada. O PWM vale `KP * erro + integral`, com KP = 25 %/°C e KI = 0,04. A saída fica limitada entre 0 e 100 %, e a integral só acumula fora da saturação (anti-windup).
- **LCD:** a linha 1 mostra a temperatura atual e a desejada. A linha 2 mostra a ação e o PWM: Resfriando, Mantendo (erro de até 1 °C) ou Desligado.
- **Proteção contra falha do sensor:** se o sensor estiver desconectado ou a leitura sair da faixa de −5 a 60 °C, a Peltier desliga e o LCD mostra "FALHA SENSOR".
- **Registro pela serial:** cada ciclo envia `tempo,temperatura,pwm` (9600 baud) para gerar gráficos. O arquivo `dados-teste-malha-aberta.csv` traz os dados do teste em malha aberta.
- **Temperatura desejada:** basta alterar a variável `T_DESEJADA` no início do código.

## Vídeo de demonstração

[Assista no YouTube](https://www.youtube.com/watch?v=LINK_DO_VIDEO)
