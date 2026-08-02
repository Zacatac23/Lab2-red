# Laboratorio 2 — Detección y corrección de errores

Implementación de un emisor en Python y un receptor en C++ utilizando Código de Hamming y CRC-32.

## Requisitos

- Python 3
- `g++` con soporte para C++17
- `make`
- Linux o WSL para compilar el receptor

## Compilar el receptor

```bash
cd cpp_receptor
make
```

## Ejecución manual

Primero ejecute el emisor:

```bash
cd python_emisor
python3 emisor.py
```

Seleccione el algoritmo y el modo manual. Copie la trama generada y luego, desde otra terminal, ejecute:

```bash
cd cpp_receptor
./receptor
```

Seleccione el modo manual, pegue la trama y elija el mismo algoritmo utilizado por el emisor.

## Ejecución por socket

Inicie primero el receptor:

```bash
cd cpp_receptor
./receptor
```

Seleccione el modo socket y el puerto deseado. Luego ejecute el emisor:

```bash
cd python_emisor
python3 emisor.py
```

Seleccione el modo socket e ingrese la dirección y el mismo puerto del receptor. El valor predeterminado es `127.0.0.1:5000`.
