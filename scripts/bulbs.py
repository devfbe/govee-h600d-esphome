"""Talks to the bulbs over ESPHome's native API. Started by bulbs.sh."""
import asyncio
import sys

import yaml
from aioesphomeapi import APIClient

RGB, WHITE = 35, 11  # colour mode bits: RGB = 1+2+32, colour temperature = 1+2+8
KEY = yaml.safe_load(open("/config/secrets.yaml"))["api_key"]


class Bulb:
    def __init__(self, address):
        self.address = address
        host, _, port = address.partition(":")
        self.api = APIClient(host, int(port or 6053), None, noise_psk=KEY)
        self.states = {}

    async def connect(self):
        await asyncio.wait_for(self.api.connect(login=True), 12)
        self.info = await self.api.device_info()
        entities, _ = await self.api.list_entities_services()
        self.light = next(e.key for e in entities if type(e).__name__ == "LightInfo")
        self.temp = next((e.key for e in entities if type(e).__name__ == "SensorInfo"), None)
        self.api.subscribe_states(lambda s: self.states.__setitem__(s.key, s))
        for _ in range(50):
            if self.light in self.states:
                return
            await asyncio.sleep(0.1)
        raise TimeoutError("no light state")

    def describe(self):
        s, t = self.states[self.light], self.states.get(self.temp)
        temp = f"{t.state:.0f} °C" if t and not t.missing_state else "–"
        return f"{self.info.name}  ESPHome {self.info.esphome_version}  chip {temp}  light {'on' if s.state else 'off'} {s.brightness:.0%}"

    def set(self, **kw):
        self.api.light_command(key=self.light, **kw)

    def restore(self, s):
        kw = dict(state=s.state, brightness=s.brightness, color_mode=int(s.color_mode))
        if int(s.color_mode) == WHITE:
            kw["color_temperature"] = s.color_temperature
        else:
            kw.update(color_brightness=s.color_brightness, rgb=(s.red, s.green, s.blue))
        self.set(**kw)


async def main():
    command, *args = sys.argv[1:]
    if command not in ("status", "dim", "colors"):
        sys.exit(f"unknown command {command}")
    percent = float(args.pop(0)) if command == "dim" else None
    bulbs = [Bulb(a) for a in args]
    results = await asyncio.gather(*(b.connect() for b in bulbs), return_exceptions=True)
    ok = [b for b, r in zip(bulbs, results) if r is None]
    if command == "dim":
        for b in ok:
            b.set(state=True, brightness=percent / 100)
        await asyncio.sleep(1.5)
    if command == "colors":
        before = [b.states[b.light] for b in ok]
        tests = [(n, dict(color_mode=RGB, color_brightness=1.0, rgb=c)) for n, c in
                 (("red", (1, 0, 0)), ("green", (0, 1, 0)), ("blue", (0, 0, 1)))]
        tests += [(n, dict(color_mode=WHITE, color_temperature=1e6 / k)) for n, k in
                  (("warm white", 2700), ("cold white", 6500))]
        for name, kw in tests:
            print(name, flush=True)
            for b in ok:
                b.set(state=True, brightness=0.15, **kw)
            await asyncio.sleep(3)
        for b, s in zip(ok, before):
            b.restore(s)
        await asyncio.sleep(1.5)
    for b, r in zip(bulbs, results):
        print(f"{b.address:22}", b.describe() if r is None else f"FAILED {type(r).__name__} {r}")
        if r is None:
            await b.api.disconnect()
    sys.exit(len(ok) != len(bulbs))


asyncio.run(main())
