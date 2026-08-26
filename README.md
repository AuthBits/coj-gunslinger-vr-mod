# CoJ Gunslinger VR

A VR conversion mod for **Call of Juarez: Gunslinger (2013)** — the goal is
stereo rendering and 6DOF head tracking, and ideally motion-controlled
gunplay, built on the game's **Chrome Engine 5 / Direct3D 9** foundation.

> **Status: Phase 0 (static recon) complete — no mod code written yet,
> nothing released.** This repository will hold **releases only**; watch it
> if you want to know the moment there is something to try. **Ask before
> pushing here** — that is the push-gate for this repo.

## What this will be

CoJ Gunslinger runs Techland's Chrome Engine 5 on Direct3D 9 (32-bit
process), and it is the first VR conversion attempted for that engine. The
expected shape (per the
[engine dossier](https://github.com/AuthBits/coj-gunslinger-vr-engine-research/blob/main/ENGINE-DOSSIER.md)): a 32-bit proxy-DLL foothold
(`winmm.dll`), a hook on the D3D9 boundary, stereo rendering — ideally
riding the engine's **built-in NVIDIA 3D Vision per-eye path** if it proves
out — per-eye submission to SteamVR/OpenXR, then head tracking, then
controllers. The go/no-go milestone is **owning the rail-driven camera**
(Phase 4 of the playbook); nothing here is built until that is proven.

## What you will need

- Your own legitimate copy of **Call of Juarez: Gunslinger** (this mod
  contains **no** game files).
- A PC VR headset (target runtime: SteamVR/OpenVR or OpenXR, in line with
  the rest of the flat2VR scene).

## The six repositories for CoJ Gunslinger VR

Everything for this game lives in six repositories, each with one job — so
you always know where to look. You are in **coj-gunslinger-vr-mod**.
(GitHub remotes created 2026-08-25.)

| Repository | What lives here |
| --- | --- |
| **[coj-gunslinger-vr-mod](https://github.com/AuthBits/coj-gunslinger-vr-mod)** ← you are here | The mod itself — once code exists, it lands here. **Releases only; ask before pushing.** |
| [coj-gunslinger-vr-dev-archive](https://github.com/AuthBits/coj-gunslinger-vr-dev-archive) | Full development history — snapshots, probes, dead ends, raw recon. |
| [coj-gunslinger-vr-modding-notes](https://github.com/AuthBits/coj-gunslinger-vr-modding-notes) | Readable field notes / progress ledger. |
| [coj-gunslinger-vr-staging](https://github.com/AuthBits/coj-gunslinger-vr-staging) 🔒 | **Private** — unverified WIP builds, cross-machine handoff. |
| [coj-gunslinger-vr-engine-research](https://github.com/AuthBits/coj-gunslinger-vr-engine-research) | Distilled engine reference (dossier) + reusable VR RE playbook. |
| [coj-gunslinger-vr-external-research](https://github.com/AuthBits/coj-gunslinger-vr-external-research) | Ongoing public-research leads, gathered separately from hands-on modding work. |

## Contributing & policy

See [CONTRIBUTING.md](CONTRIBUTING.md) — how we credit and link sources, our
**study-everything-public but write-our-own-code** rule (we copy no one else's
source code or files, any license or price), the terms for reusing our work
(free, with credit), and how to request a correction or removal.
