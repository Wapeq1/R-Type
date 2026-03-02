# Lobby

Create a config.json with the binary if u want to config the UI of the lobby

## Compilation

```bash
cd build ; cmake .. ; cmake --build . ; ./rtype_lobby
```

Or simply do "make"

If you encounter a problem use "make re", it will clean some .moc that sometimes make compilation, after huge progress, crash

## Config

```json
{
  "background": {
    "tile": {
      "scale": 0.27,
      "opacity": 0.4,
      "spacing": 90,
      "diagonalSpacing": 155
    },
    "animation": {
      "angle": 45.0,
      "speed": 30.0,
      "fps": 60
    },
    "colors": {
      "background": {
        "r": 10,
        "g": 10,
        "b": 12
      }
    }
  },
  "menu": {
    "marginPercent": 0.08,
    "heightPercent": 0.80,
    "borderRadius": 15,
    "borderWidth": 2,
    "colors": {
      "background": {
        "r": 30,
        "g": 30,
        "b": 35,
        "a": 245
      },
      "border": {
        "r": 60,
        "g": 60,
        "b": 70
      }
    }
  }
}

```