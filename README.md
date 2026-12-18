# gimmepkg

## A simple package manager to install programs through a system similar to pacman

### Acknowledgements
This was created after watching [tonybtw](https://www.youtube.com/@tony-btw)'s video [How Package Managers Actually Work (2028 Edition)](https://www.youtube.com/watch?v=X1MnTPhnCfg), so a lot of the code is his. I will be working on adding new features, but while it is still fundamentally his code there will be no license on this project since I don't feel comfortable licensing this code in its current state. 
This code uses [optparse](https://github.com/skeeto/optparse) to remain portable while also allowing GNU-style long-flags.

### Installing
First, start by cloning this git repo into or downloading the latest release in the releases tab and running make inside of it to build gimmepkg. In the root of the repo you will find a named gimmepkg. To install this, we will be making a Pkgfile.
Next, you need create the PORTS and the DB directories, the default for these directories are /usr/ports and /var/lib/gimmepkg, but can be changed easily by editing include/config.c and changing PORTS and DB toto your preferred directories, and then recompiling with make. 
```sh
mkdir -pv /usr/ports # or your preferred PORTS directory
mkdir -pv /var/lib/gimmepkg # or your preferred DB directory
```
Next you will need to create a Pkgfile to be able to build gimmepkg and install it from your already created binary. To do this, create a directory named gimmepkg inside of PORTS and then create a file named Pkgfile inside of that directory like this.
```sh
mkdir -v /usr/ports/gimmepkg
touch /usr/ports/gimmepkg/Pkgfile
```
You can then open up that file with your favorite text editor, or write into it using cat and copy this into the file.
```gimmepkg
name=gimmepkg
version=0.0.2
release=1
source=(https://github.com/Apricityamazing/$name/releases/download/$version/$name-$version.tar.gz)

build() {
    cd $name-$version 
    make 
    make DESTDIR=$PKG install
}
```
Or with cat:
```sh
cat > /usr/ports/gimmepkg/Pkgfile << "EOF"
name=gimmepkg
version=0.0.2
release=1
source=(https://github.com/Apricityamazing/$name/releases/download/$version/$name-$version.tar.gz)

build() {
    cd $name-$version
    make 
    make DESTDIR=$PKG install
}
EOF
```

Then to install globally, use the local binary to install it, and gimmepkg should now be in your path
```sh
./gimmepkg -i gimmepkg
```
### Usage
Create a Pkgfile in the same way as documented in the installation and then run gimmepkg on that file.
```sh
gimmepkg -i mypkg
```

After it is installed you can also run -r to remove the installed package.
```sh
gimmepkg -r mypkg
```

### Dependencies
- tar
- a shell
- some implementation of the unix coreutils
- make
- curl (only required for getting remote packages) 

### Goals
- Maximize portability
- Make it possible to track dependencies
- Make an easy way to quickly write a Pkgfile through gimmepkg itself
- Better documentation

