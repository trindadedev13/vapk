# VApk
- A Lightweight and Fast Android Package Builder CLI. 

# Documentation
- See all docs at [Docs](https://codeberg.org/trindadedev/VApk/src/branch/main/docs/config.rst)

# TODO for Release 1.0.0
 - [X] Basic Build
 - [ ] .jar libraries
 - [ ] Depencency Resolver
 - [X] Native Build
 - [ ] Kotlin

# Building from source

## Dependencies

- `ruby` for building
- `CMake 3.22 or above` for building.
- `gcc or clang` for building.

## Build
- Well, to build it, you just need to run this command below:

```bash
ruby make.rb
```

## Build & Install
- Well, to build and install, you just need to run this command below:

```bash
ruby make.rb --install
```

# Usage
  Well, to use VApk, you need the following dependencies:  

- `aapt2` for builing resources
- `JDK` for building java
- `JDK jar` for build a jar file
- `jarsigner` to sign the APK
- `d8` for dexing
- `zip` to add files into .apk
- `zipalign` to align the apk (for performance)


## Run Command
  After installing all dependencies, you can finally use the program!!!  
  ```bash
  vapk run <project-path>
  ```

## Clean Command
  If you want to clean build files, use:  
  ```bash
  vapk clean <project-path>
  ```