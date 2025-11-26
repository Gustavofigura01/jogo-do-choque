# ⚡ Jogo do Choque

Jogo de habilidade onde você guia uma argola por um percurso sinuoso sem encostar. Encostar = choque! 

## 🎮 Como Funciona

- Percorra o trilho com a argola metálica
- Se encostar: buzzer bipa + leva choque (3 vidas)
- Se perder todas as vidas: música de derrota 😢
- Se completar: música de vitória do Mario 🎵

## 🔧 Pinagem (STM32F103C8 - Blue Pill)

| Pino | Função |
|------|--------|
| PA0, PA1 | Buzzer (PWM) |
| PA2 | Saída do choque (relé/transistor) |
| PA3 | Sensor de toque (argola → GND) |
| PA4 | Botão de vitória (fim do percurso) |
| PA5 | LED vida 1 |
| PA6 | LED vida 2 |
| PA7 | LED vida 3 |

## 🔌 Esquema de Ligação

```
Argola ──────┬──── PA3 (pull-up interno)
             │
Fio percurso ┴──── GND

Botão fim ───┬──── PA4 (pull-up interno)
             └──── GND

PA2 ─── Transistor/Relé ─── Sistema de choque
```

## 🚀 Upload

```bash
pio run --target upload
```

## ⚠️ Segurança

Use apenas sistemas de choque de baixa voltagem (máx 9V). Projeto educacional.

---

**Autor**: [Gustavo](https://github.com/Gustavofigura01)
