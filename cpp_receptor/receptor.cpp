// Laboratorio 2 - Esquemas de Deteccion y Correccion de Errores
// RECEPTOR (C++)
//
// Arquitectura de capas:
//     Transmision (sockets) -> Enlace -> Presentacion -> Aplicacion
//
// Algoritmos implementados en la capa de Enlace:
//     - Correccion: Codigo de Hamming (generico)
//     - Deteccion : CRC-32 (division binaria, polinomio IEEE 802.3)
//
// Compilar:  make          (ver Makefile)
// Ejecutar:  ./receptor

#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <cmath>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

// ---------------------------------------------------------------------------
// CAPA DE ENLACE: Hamming
// ---------------------------------------------------------------------------

// Decodifica/corrige una trama Hamming. Devuelve los bits de datos corregidos
// y reporta la posicion de error (0 = sin error) via 'errorPos'.
std::string hammingDecode(const std::string &bits, int &errorPos) {
    int n = (int)bits.size();
    std::vector<char> encoded(n + 1, '0'); // 1-indexado
    for (int i = 1; i <= n; i++) encoded[i] = bits[i - 1];

    int r = 0;
    while ((1 << r) <= n) r++;

    int syndrome = 0;
    for (int p = 0; p < r; p++) {
        int pos = 1 << p;
        if (pos > n) break;
        int parity = 0;
        for (int i = 1; i <= n; i++) {
            if (i & pos) parity ^= (encoded[i] - '0');
        }
        if (parity != 0) syndrome += pos;
    }

    errorPos = syndrome;
    if (errorPos != 0 && errorPos <= n) {
        encoded[errorPos] = (encoded[errorPos] == '0') ? '1' : '0';
    }

    std::string dataBits;
    for (int i = 1; i <= n; i++) {
        if (i & (i - 1)) { // no es potencia de 2 -> bit de dato
            dataBits += encoded[i];
        }
    }
    return dataBits;
}

// ---------------------------------------------------------------------------
// CAPA DE ENLACE: CRC-32
// ---------------------------------------------------------------------------

// Calcula el residuo de dividir 'bits' entre el polinomio CRC-32 estandar.
std::string crc32Remainder(const std::string &bits) {
    static const std::string poly = "100000100110000010001110110110111"; // 33 bits
    std::vector<char> data(bits.begin(), bits.end());
    int n = (int)data.size() - 32;
    for (int i = 0; i < n; i++) {
        if (data[i] == '1') {
            for (size_t j = 0; j < poly.size(); j++) {
                data[i + j] = ((data[i + j] - '0') ^ (poly[j] - '0')) + '0';
            }
        }
    }
    return std::string(data.end() - 32, data.end());
}

// Verifica una trama CRC-32. Devuelve true si no hay error.
bool crc32Verify(const std::string &bits) {
    std::string remainder = crc32Remainder(bits);
    for (char c : remainder) if (c != '0') return false;
    return true;
}

// ---------------------------------------------------------------------------
// CAPA DE PRESENTACION
// ---------------------------------------------------------------------------

std::string decodificarMensaje(const std::string &bits) {
    std::string texto;
    for (size_t i = 0; i + 8 <= bits.size(); i += 8) {
        std::string byte = bits.substr(i, 8);
        char c = (char)std::stoi(byte, nullptr, 2);
        texto += c;
    }
    return texto;
}

// ---------------------------------------------------------------------------
// CAPA DE ENLACE (wrapper) + CAPA DE APLICACION (mostrar resultado)
// ---------------------------------------------------------------------------

void procesarTrama(const std::string &trama, const std::string &algoritmo) {
    std::cout << "\n[ENLACE] Verificando integridad con " << algoritmo << "...\n";

    if (algoritmo == "hamming") {
        int errorPos = 0;
        std::string dataBits = hammingDecode(trama, errorPos);
        if (errorPos == 0) {
            std::cout << "[RESULTADO] Sin errores. Trama recibida exitosamente.\n";
        } else {
            std::cout << "[RESULTADO] Se detecto un error en la posicion " << errorPos
                      << ". Se corrigio automaticamente.\n";
        }
        std::string texto = decodificarMensaje(dataBits);
        std::cout << "[APLICACION] Mensaje: " << texto << "\n";
        std::cout << "(Nota: Hamming solo garantiza correccion de 1 bit erroneo; "
                     "con 2+ errores puede corregir hacia un valor incorrecto sin darse cuenta).\n";
    } else if (algoritmo == "crc32") {
        bool ok = crc32Verify(trama);
        if (ok) {
            std::string dataBits = trama.substr(0, trama.size() - 32);
            std::string texto = decodificarMensaje(dataBits);
            std::cout << "[RESULTADO] Sin errores. Trama recibida exitosamente.\n";
            std::cout << "[APLICACION] Mensaje: " << texto << "\n";
        } else {
            std::cout << "[RESULTADO] Se detecto un error. Trama descartada (CRC-32 no corrige).\n";
        }
    } else {
        std::cout << "Algoritmo no soportado.\n";
    }
}

// ---------------------------------------------------------------------------
// CAPA DE TRANSMISION: servidor de sockets
// ---------------------------------------------------------------------------

std::string recibirInformacion(int puerto) {
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(puerto);

    bind(serverFd, (struct sockaddr *)&address, sizeof(address));
    listen(serverFd, 1);
    std::cout << "[TRANSMISION] Escuchando en el puerto " << puerto << "...\n";

    int clientFd = accept(serverFd, nullptr, nullptr);
    char buffer[65536] = {0};
    std::string trama;
    ssize_t bytesRead;
    while ((bytesRead = read(clientFd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytesRead] = '\0';
        trama += buffer;
    }
    close(clientFd);
    close(serverFd);
    return trama;
}

// ---------------------------------------------------------------------------
// MAIN
// ---------------------------------------------------------------------------

int main() {
    std::cout << "=== RECEPTOR (C++) ===\n";
    std::cout << "Modo de recepcion:\n";
    std::cout << "  1) Manual -> pega la trama recibida del emisor\n";
    std::cout << "  2) Socket -> escucha en un puerto TCP y recibe la trama\n";
    std::cout << "Opcion [1/2]: ";
    std::string modo;
    std::getline(std::cin, modo);

    std::string trama;
    if (modo == "2") {
        std::cout << "Puerto a escuchar [5000]: ";
        std::string puertoStr;
        std::getline(std::cin, puertoStr);
        int puerto = puertoStr.empty() ? 5000 : std::stoi(puertoStr);
        trama = recibirInformacion(puerto);
    } else {
        std::cout << "Pegue la trama binaria recibida: ";
        std::getline(std::cin, trama);
    }

    std::cout << "Algoritmo utilizado por el emisor:\n";
    std::cout << "  1) Hamming\n";
    std::cout << "  2) CRC-32\n";
    std::cout << "Opcion [1/2]: ";
    std::string opcion;
    std::getline(std::cin, opcion);
    std::string algoritmo = (opcion == "1") ? "hamming" : "crc32";

    procesarTrama(trama, algoritmo);

    return 0;
}
