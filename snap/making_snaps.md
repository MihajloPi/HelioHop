# Making the Snap package

A snap contains a program and everything it needs, and runs on many Linux
distributions.

## Build and install

Run these commands in the main folder of the project:

```bash
sudo snap install snapcraft --classic
snapcraft
sudo snap install --dangerous heliohop_*.snap
```

`--dangerous` is needed because the package isn't signed.

`snapcraft.yaml` builds the source code in the current folder. To build a
published version instead, set `source` to the address of its Git repository.

## Use

The program is called `heliohop` and accepts the same
[options](../docs/output.md) as `heliohop-cli`. In your input files, set:

```
DataFilePath "/snap/heliohop/current/usr/share/iturhfprop/data/"
```

The snap can read and write files only in your home folder, except in hidden
folders.
