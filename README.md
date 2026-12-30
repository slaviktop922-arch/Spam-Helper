# Spam Booster

Spam Booster is a Geode mod for Geometry Dash 2.2081.

## What it does

- Limits jump-input frequency while the player is in Wave mode.
- Lets you choose a maximum accepted CPS from 5 to 30.
- Shows the accepted CPS over the most recent second in a small in-level HUD.
- Can optionally apply the limiter outside Wave mode.

The limiter is **off by default**. Enable it in Geode's mod settings when you want it active. The default scope is Wave Only.

## Build

The GitHub Actions workflow builds Windows and Android 64-bit packages. It uses Geode SDK v5.11.2 and targets Geometry Dash 2.2081.

For a local build, install the matching Geode SDK and run:

```sh
geode build
```
