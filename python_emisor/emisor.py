"""
Laboratorio 2 - Esquemas de Deteccion y Correccion de Errores
EMISOR (Python)

Arquitectura de capas:
    Aplicacion -> Presentacion -> Enlace -> Ruido -> Transmision (sockets)

Algoritmos implementados en la capa de Enlace:
    - Correccion: Codigo de Hamming (generico, para cualquier m que cumpla m+r+1 <= 2^r)
    - Deteccion : CRC-32 (division binaria con el polinomio estandar IEEE 802.3)

Uso:
    python3 emisor.py
"""

import random
import socket

# ---------------------------------------------------------------------------
# CAPA DE ENLACE: algoritmos de integridad
# ---------------------------------------------------------------------------

def hamming_encode(data_bits: str) -> str:
    """Codifica data_bits (string de 0/1) usando Hamming generico.
    Encuentra el minimo r tal que (m + r + 1) <= 2^r y agrega r bits de
    paridad en las posiciones potencia de 2 (1-indexado)."""
    m = len(data_bits)
    r = 0
    while (m + r + 1) > 2 ** r:
        r += 1

    n = m + r
    encoded = ['0'] * (n + 1)  # 1-indexado, encoded[0] no se usa

    j = 0
    for i in range(1, n + 1):
        if (i & (i - 1)) != 0:  # no es potencia de 2 -> posicion de dato
            encoded[i] = data_bits[j]
            j += 1

    for p in range(r):
        pos = 2 ** p
        parity = 0
        for i in range(1, n + 1):
            if i != pos and (i & pos):
                parity ^= int(encoded[i])
        encoded[pos] = str(parity)

    return ''.join(encoded[1:])


def crc32_remainder(bits: str) -> str:
    """Calcula el residuo de la division binaria (XOR) de 'bits' entre el
    polinomio estandar CRC-32 (0x104C11DB7, grado 32, 33 bits incluyendo el
    bit lider). Los ultimos 32 bits de 'bits' se asumen como espacio del
    residuo (ceros al codificar, o el CRC recibido al verificar)."""
    poly = '100000100110000010001110110110111'  # x^32+x^26+x^23+...+1 (33 bits)
    data = list(bits)
    n = len(data) - 32
    for i in range(n):
        if data[i] == '1':
            for j in range(len(poly)):
                data[i + j] = str(int(data[i + j]) ^ int(poly[j]))
    return ''.join(data[-32:])


def crc32_encode(data_bits: str) -> str:
    crc = crc32_remainder(data_bits + '0' * 32)
    return data_bits + crc


# ---------------------------------------------------------------------------
# CAPA DE PRESENTACION
# ---------------------------------------------------------------------------

def codificar_mensaje(texto: str) -> str:
    """Convierte cada caracter a su representacion ASCII binaria de 8 bits."""
    return ''.join(format(ord(c), '08b') for c in texto)


# ---------------------------------------------------------------------------
# CAPA DE ENLACE (wrapper)
# ---------------------------------------------------------------------------

def calcular_integridad(bits: str, algoritmo: str) -> str:
    if algoritmo == 'hamming':
        return hamming_encode(bits)
    elif algoritmo == 'crc32':
        return crc32_encode(bits)
    else:
        raise ValueError('Algoritmo no soportado')


# ---------------------------------------------------------------------------
# CAPA DE RUIDO
# ---------------------------------------------------------------------------

def aplicar_ruido(bits: str, tasa_error: float) -> str:
    """Invierte cada bit de forma independiente con probabilidad tasa_error
    (por ejemplo 1/100 = 0.01)."""
    ruidosa = list(bits)
    flips = []
    for i in range(len(ruidosa)):
        if random.random() < tasa_error:
            ruidosa[i] = '1' if ruidosa[i] == '0' else '0'
            flips.append(i)
    return ''.join(ruidosa), flips


# ---------------------------------------------------------------------------
# CAPA DE TRANSMISION
# ---------------------------------------------------------------------------

def enviar_informacion(trama: str, host: str, puerto: int):
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.connect((host, puerto))
        s.sendall(trama.encode('utf-8'))
    print("[TRANSMISION] Trama enviada por socket.")


# ---------------------------------------------------------------------------
# CAPA DE APLICACION
# ---------------------------------------------------------------------------

def solicitar_mensaje():
    print("=== EMISOR (Python) ===")
    texto = input("Ingrese el mensaje a enviar (texto, se convertira a ASCII binario): ")
    print("Seleccione el algoritmo a utilizar:")
    print("  1) Hamming (correccion de errores)")
    print("  2) CRC-32  (deteccion de errores)")
    opcion = input("Opcion [1/2]: ").strip()
    algoritmo = 'hamming' if opcion == '1' else 'crc32'
    return texto, algoritmo


def main():
    texto, algoritmo = solicitar_mensaje()

    # Presentacion
    bits = codificar_mensaje(texto)
    print(f"\n[PRESENTACION] Mensaje codificado en ASCII binario:\n{bits}")

    # Enlace
    trama = calcular_integridad(bits, algoritmo)
    print(f"\n[ENLACE] Trama con redundancia ({algoritmo}):\n{trama}")

    # Modo de operacion
    print("\nModo de envio:")
    print("  1) Manual  -> solo se imprime la trama para copiarla/alterarla y pegarla en el receptor (recomendado para las Pruebas 1/2/3 del reporte)")
    print("  2) Socket  -> se aplica ruido automatico y se envia por red al receptor")
    modo = input("Opcion [1/2]: ").strip()

    if modo == '2':
        try:
            tasa = float(input("Tasa de error por bit (ej. 0.01 para 1/100): ").strip() or "0")
        except ValueError:
            tasa = 0.0
        host = input("Host del receptor [127.0.0.1]: ").strip() or "127.0.0.1"
        try:
            puerto = int(input("Puerto del receptor [5000]: ").strip() or "5000")
        except ValueError:
            puerto = 5000

        trama_ruidosa, flips = aplicar_ruido(trama, tasa)
        if flips:
            print(f"[RUIDO] Bits alterados en las posiciones: {flips}")
        else:
            print("[RUIDO] No se altero ningun bit en esta transmision.")
        print(f"[RUIDO] Trama final a transmitir:\n{trama_ruidosa}")

        enviar_informacion(trama_ruidosa, host, puerto)
    else:
        print("\n>>> Copie la siguiente trama y peguela en el receptor.")
        print(">>> Para las pruebas del reporte, altere 1 o 2+ bits manualmente antes de pegarla:")
        print(trama)


if __name__ == '__main__':
    main()
