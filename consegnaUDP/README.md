# Esonero socket UDP e DNS — G19

**Sistema operativo del gruppo** — macOS  
**Linguaggio** — C11  
**Progetti Eclipse CDT** — clientUDP_G19 e serverUDP_G19

## Protocollo

1. Il client legge il nome host e la porta del server. Risolve il nome in IPv4
   con gethostbyname e invia il saluto iniziale «ciao» seguito da LF.
2. Il server ricava il nome del mittente con gethostbyaddr, stampa il saluto e
   il nome, poi invia «OK» all’indirizzo e alla porta ottenuti da recvfrom.
   Se il nome non è risolvibile, stampa l’indirizzo IPv4.
3. Il client stampa «OK» e legge una stringa. Ogni stringa alfanumerica ASCII,
   fino a 1024 caratteri, viene inviata in un singolo datagramma.
4. Il server converte in maiuscolo le vocali a, e, i, o, u, conserva gli altri
   caratteri e invia la stringa intera al mittente.
5. Il client stampa le vocali maiuscole nell’ordine ricevuto. Una riga vuota
   chiude il client. Il server rimane in attesa di datagrammi.

Il carattere LF distingue il saluto dalle stringhe alfanumeriche.
I datagrammi delle richieste contengono soltanto i caratteri digitati.
Il client attende fino a cinque secondi per ciascuna ricezione. Nessuna
ritrasmissione automatica viene effettuata.

## Compilazione con Eclipse CDT

1. Apri **File → Import → General → Existing Projects into Workspace**.
2. Come directory radice scegli consegnaUDP. Importa clientUDP_G19 e
   serverUDP_G19. I file socket_udp.h sono già nei rispettivi progetti.
3. Per entrambi scegli **Project → Build Configurations → Set Active** e
   seleziona **Debug** su macOS o **Debug Windows** su Windows. Poi usa
   **Project → Build Project**.

Su macOS, usa Eclipse IDE for C/C++ Developers e gli strumenti da riga di
comando di Xcode (xcode-select --install). Gli eseguibili sono
serverUDP_G19/Debug/server e clientUDP_G19/Debug/client.

Su Windows 11 x64, installa MSYS2 in `C:\msys64` e apri **MSYS2 UCRT64**.
[Sito ufficiale MSYS2](https://www.msys2.org/)

Installa GCC con questo comando.

    pacman -S --needed mingw-w64-ucrt-x86_64-gcc

Aggiungi `C:\msys64\ucrt64\bin` al Path dell’utente. Verifica
l’installazione con `gcc --version` in una nuova PowerShell e riapri Eclipse.
La configurazione **Debug Windows** usa MinGW e collega Winsock (ws2_32).
Gli eseguibili si trovano nella cartella Debug Windows di ciascun progetto.
Non occorre configurare la libreria manualmente.

## Compilazione da terminale su macOS o Linux

Da consegnaUDP:

    cc -std=c11 -Wall -Wextra -Wpedantic serverUDP_G19/server.c -o serverUDP_G19/server
    cc -std=c11 -Wall -Wextra -Wpedantic clientUDP_G19/client.c -o clientUDP_G19/client

Su Windows, con GCC di MinGW in PowerShell e dalla stessa cartella:

    gcc -std=c11 .\serverUDP_G19\server.c -o .\server.exe -lws2_32
    gcc -std=c11 .\clientUDP_G19\client.c -o .\client.exe -lws2_32

## Avvio e prova

Da consegnaUDP, apri due finestre del terminale. Avvia il server nella prima
e il client nella seconda. La porta 5051 è quella predefinita del server.

    ./serverUDP_G19/server 5051
    ./clientUDP_G19/client

Se hai compilato in Eclipse su macOS, usa ./serverUDP_G19/Debug/server 5051
e ./clientUDP_G19/Debug/client. In Windows PowerShell, per una compilazione
da Eclipse usa:

    & '.\serverUDP_G19\Debug Windows\server.exe' 5051
    & '.\clientUDP_G19\Debug Windows\client.exe'

Per la compilazione diretta da PowerShell, esegui .\server.exe 5051 e
.\client.exe, rispettivamente.

Nel client, inserisci `localhost` e `5051`. Nella prova locale il server
mostra `localhost: ciao` e il client stampa `OK`.

- Inserisci Reti2026Uniba. Il server restituisce REtI2026UnIbA e il client
  stampa EIUIA.
- Inserisci casa3. Il server restituisce cAsA3 e il client stampa AA.
- Inserisci 109. Il client stampa una riga vuota perché la stringa contiene
  solo cifre, poi chiede altro testo.
- Premi Invio su una riga vuota. Il client termina. Riavvia solo il client
  per verificare che lo stesso server risponda ancora.

Per fermare il server premi Ctrl+C nel suo terminale.
