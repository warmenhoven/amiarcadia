// INCLUDES---------------------------------------------------------------

#ifdef WIN32
    #if _MSC_VER >= 1400
        #include <winsock2.h>
        #include <ws2tcpip.h>
    #endif
    #include "ibm.h"
    #if _MSC_VER < 1400
        #include "ws2tcpip.h"
    #endif
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h> // atof()

#ifdef AMIGA
    #include <proto/locale.h> // GetCatalogStr()
    #include "amiga.h"
#endif

#include "aa.h"
#define CATCOMP_NUMBERS
#define CATCOMP_BLOCK
#ifdef WIN32
    #define EXEC_TYPES_H
    #include "aa_strings.h"
    #undef EXEC_TYPES_H
#endif
#ifdef AMIGA
    #include "aa_strings.h"
    #if defined(__SASC) || defined(__VBCC__)
        #define htonl(x)   (x)
        #define htons(x)   (x)
    #else
        #include <netinet/in.h>
        #ifndef __MORPHOS__
            #include <proto/bsdsocket.h>
        #else
            #define _SYS_SOCKET_H_
        #endif
    #endif
    #ifndef __amigaos4__
        #define h_addr                h_addr_list[0] /* address, for backward compatiblity */
    #endif
    #define _IOC(inout,group,num,len) (inout | ((len & IOCPARM_MASK) << 16) | ((group) << 8) | (num))
    #define _IOW(g,n,t)               _IOC(IOC_IN, (g), (n), sizeof(t))
    #define FIONBIO                   _IOW('f', 126, long) /* set/clear non-blocking i/o */
//  #define EAGAIN                    35        /* Resource temporarily unavailable */
    #define EWOULDBLOCK               EAGAIN        /* Operation would block */
    #define WSAEWOULDBLOCK            EWOULDBLOCK
    #if defined(__SASC) || defined(__VBCC__)
        typedef unsigned long         u_long;
    #endif
    typedef u_long                    n_long; /* long as received from the net */
    #ifndef INADDR_ANY
        #define INADDR_ANY            (u_long)0x00000000
    #endif
    #define IOCPARM_MASK              0x1fff /* parameter length, at most 13 bits */
    #define IOC_IN                    0x80000000 /* copy in parameters */
#endif

#ifdef WIN32
    #include <commctrl.h>
    #include "resource.h"
#endif

// EXPORTED VARIABLES-----------------------------------------------------

EXPORT FLAG   aborting           = FALSE;
EXPORT TEXT   netmsg_out[80 + 1] = "",
              usermsg[80 + 1]    = "";
EXPORT SOCKET Socket             = INVALID_SOCKET;

// IMPORTED VARIABLES-----------------------------------------------------

IMPORT     TEXT            hostname[256 + 1];
IMPORT     UWORD           netport;
IMPORT     int             connected;
#ifdef AMIGA
    IMPORT struct Catalog* CatalogPtr;
    IMPORT struct Library* SocketBase;
#endif
#ifdef WIN32
    IMPORT int             CatalogPtr; // APTR doesn't work
#endif

// MODULE VARIABLES-------------------------------------------------------

MODULE TEXT replystring[1000 + 1];

// MODULE FUNCTIONS-------------------------------------------------------

MODULE void ConnectAsClient_IPv4(const char* Server);
MODULE void ActAsServer_IPv4(void);

// EXPORTED CODE----------------------------------------------------------

EXPORT void NetPlay(int Switch)
{   int i;

#ifdef AMIGA
    if (!SocketBase)
    {   return;
    }
#endif

    switch (Switch)
    {
    case NET_OFF:
        // Disconnect netplay
        NetClose();
    acase NET_SERVER:
        // If already connected, drop out
        if (connected != NET_OFF)
        {   break;
        }

#ifdef USEIPV6
        ActAsServer_IPv6();
#else
        ActAsServer_IPv4();
#endif
    acase NET_CLIENT:
        // If already connected, drop out
        if (connected != NET_OFF)
        {   break;
        }

        aborting = FALSE;
        sound_off(FALSE);
        hostnamewindow();
        sound_on(TRUE);
        if (!hostname[0] || aborting)
        {   aborting = FALSE;

            zprintf
            (   TEXTPEN_NET,
                LLL(
                    MSG_CANCELLED,
                    "Cancelled.\n\n"
            )   );
            return;
        }

        // convert to lower case
        for (i = 0; i < (int) strlen((const char*) hostname); i++)
        {   if (hostname[i] >= 'A' && hostname[i] <= 'Z')
            {   hostname[i] += 32;
        }   }

        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_CONNECTINGASCLIENT,
                "Connecting as client to server at %s on port %d...please wait...\n"
            ),
            hostname,
            (int) netport
        );
        lockgui();
#ifdef USEIPV6
        ConnectAsClient_IPv6(              hostname);
#else
        ConnectAsClient_IPv4((const char*) hostname);
#endif
        unlockgui();
    }

    settitle();
}

EXPORT void NetClose(void)
{
#ifdef AMIGA
    if (!SocketBase)
    {   return;
    }
#endif

    if (Socket != INVALID_SOCKET)
    {   // assert(connected != NET_OFF);

        DISCARD CloseSocket(Socket);
        Socket = INVALID_SOCKET;
        connected = NET_OFF;
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_DISCONNECTED,
                "Disconnected.\n"
        )   );
        updatemenus();
}   }

EXPORT FLAG NetSend(const char* Out, int N)
{   int I, J;

    if
    (   Socket == INVALID_SOCKET
#ifdef AMIGA
     || !SocketBase
#endif
    )
    {   return FALSE;
    }

    // Send data
    for (I = J = N; (J >= 0) && I;)
    {   J = (int) send(Socket, (APTR) Out, (LONG) I, 0); // OS4 needs the APTR cast!
        if (J > 0)
        {   Out += J;
            I   -= J;
    }   }
    if (I)
    {   return FALSE;
    }

    return TRUE;
}
EXPORT FLAG NetRecv(char* In, int N)
{   int I, J;

    if
    (   Socket == INVALID_SOCKET
#ifdef AMIGA
     || !SocketBase
#endif
    )
    {   return FALSE;
    }

    // Receive data
    for (I = J = N; (J >= 0) && I;)
    {   J = (int) recv(Socket, (UBYTE*) In, I, 0);
        if (J > 0)
        {   In += J;
            I  -= J;
    }   }
    if (I)
    {   return FALSE;
    }

    return TRUE;
}

EXPORT FLAG NetSendByte(UBYTE value)
{
#ifdef AMIGA
    if (!SocketBase)
    {   return FALSE;
    }
#endif

    /* Have to have a socket */
    if (Socket == INVALID_SOCKET)
    {   return FALSE;
    }

    /* Send data */
    if (send(Socket, &value, 1, 0) > 0)
    {   return TRUE;
    } // implied else
    return FALSE;
}

EXPORT UBYTE NetReceiveByte(void)
{   FAST UBYTE value;

#ifdef AMIGA
    if (!SocketBase)
    {   return 0;
    }
#endif

    /* Have to have a socket */
    if (Socket == INVALID_SOCKET)
    {   return 0;
    }

    /* Send data */
    if (recv(Socket, &value, 1, 0) > 0)
    {   return value;
    } // implied else
    return 0;

    /* When successful, returns 0..255.
       When failed, returns 0.
       Therefore, 0 can mean either success or failure :-( . */
}

EXPORT void send_usermsg(int msglen)
{   if (!msglen)
    {   return;
    }

#ifdef LOGNETWORK
    zprintf(TEXTPEN_VERBOSE, "%s: Sending  \"%s\".\n", (connected == NET_SERVER) ? "Server" : "Client", netmsg_out);
#endif
    DISCARD NetSend((const char*) netmsg_out, msglen);

    netmsg_out[0] = EOS;
}
EXPORT void recv_usermsg(int msglen)
{   if (!msglen)
    {   return;
    }

    if (NetRecv((char*) usermsg, msglen))
    {   usermsg[msglen] = EOS;
#ifdef LOGNETWORK
        zprintf(TEXTPEN_VERBOSE, "%s: Received \"%s\".\n", (connected == NET_SERVER) ? "Server" : "Client", usermsg);
#endif

        dogamename();
}   }

#ifdef WIN32
EXPORT void ActAsServer_IPv6(void)
{   ADDRINFO            Hints;
    ADDRINFO           *AddrInfo,
                       *AI;
    TEXT                netportstr[5 + 1];
    int                 FromLength,
                        i,
                        NumSocks,
                        Reuse = 1;
    SOCKET              LSocket[FD_SETSIZE];
    struct sockaddr_storage From;
    struct sockaddr_in* sockaddr_ipv4;
    LPSOCKADDR          sockaddr_ip;
    char                ipstringbuffer[46];
    DWORD               ipbufferlength = 46;
    unsigned long       J;

    NetClose();

    // Look up server address
    memset(&Hints, 0, sizeof(Hints));
    Hints.ai_family   = PF_UNSPEC;
    Hints.ai_socktype = SOCK_STREAM;
    Hints.ai_flags    = AI_PASSIVE;
    sprintf(netportstr, "%d", (int) netport);
    if ((getaddrinfo(NULL, netportstr, &Hints, &AddrInfo)))
    {   zprintf
        (   TEXTPEN_NET,
            (STRPTR)LLL(
                MSG_NET_NOGETHOSTNAME,
                "Can't get hostname!\n"
        )   );
        return;
    }

    // For each address getaddrinfo returned, we create a new socket,
    // bind that address to it, and create a queue to listen on.
    for (i = 0, AI = AddrInfo; AI != NULL; AI = AI->ai_next)
    {
#ifdef VERBOSE
        zprintf(TEXTPEN_VERBOSE, "Socket type:    ");
        if (AI->ai_socktype == SOCK_STREAM)
        {   zprintf(TEXTPEN_VERBOSE, "Stream\n");
        } else
        {   zprintf(TEXTPEN_VERBOSE, "%d\n", AI->ai_socktype);
        }
        zprintf(TEXTPEN_VERBOSE, "Protocol:       ");
        switch (AI->ai_protocol)
		{
        case IPPROTO_IP:
            zprintf(TEXTPEN_VERBOSE, "IP\n");
        acase IPPROTO_IPV4:
            zprintf(TEXTPEN_VERBOSE, "IPv4\n");
        acase IPPROTO_IPV6:
            zprintf(TEXTPEN_VERBOSE, "IPv6\n");
        adefault:
            zprintf(TEXTPEN_VERBOSE, "%d\n", AI->ai_protocol);
        }
        zprintf(TEXTPEN_VERBOSE, "Flags:          %d\n", AI->ai_flags);     //  4 = AI_NUMERICHOST
        zprintf(TEXTPEN_VERBOSE, "Address length: %d\n", AI->ai_addrlen);   // 16
#endif

        if (i == FD_SETSIZE)
        {
#ifdef VERBOSE
            zprintf(TEXTPEN_VERBOSE, "Too many addresses!\n");
#endif
            break;
        }

        switch (AI->ai_family)
        {
        case PF_INET:
            sockaddr_ipv4 = (struct sockaddr_in*) AI->ai_addr;
            strcpy(hostname, Inet_NtoA(sockaddr_ipv4->sin_addr));
#ifdef VERBOSE
            zprintf(TEXTPEN_VERBOSE, "IPv4 address:   %s\n", hostname);
#endif
        acase PF_INET6:
            // We use WSAAddressToString since it is supported on Windows XP and later
            sockaddr_ip = (LPSOCKADDR) AI->ai_addr;
            // The buffer length is changed by each call to WSAAddresstoString
            // So we need to set it for each iteration through the loop for safety
            ipbufferlength = 46;
            if (WSAAddressToString
            (   sockaddr_ip,
                (DWORD) AI->ai_addrlen,
                NULL,
                ipstringbuffer,
                &ipbufferlength
            ))
            {   ;
#ifdef VERBOSE
                zprintf(TEXTPEN_VERBOSE, "Can't get IPv6 address (error code %d)!\n", WSAGetLastError());
#endif
            } else
            {   strcpy(hostname, ipstringbuffer);
#ifdef VERBOSE
                zprintf(TEXTPEN_VERBOSE, "IPv6 address:   %s\n", hostname);
#endif
            }
        adefault:
#ifdef VERBOSE
            zprintf(TEXTPEN_VERBOSE, "Unsupported family (must be IPv4 or IPv6)!\n");
#endif
            continue;
        }

        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_ACTINGASSERVER,
                "Acting as server at %s on port %d...\n"
            ),
            hostname,
            (int) netport
        );
        // Open a socket with the correct address family for this address
        LSocket[i] = socket(AI->ai_family, AI->ai_socktype, AI->ai_protocol);
        if (LSocket[i] == INVALID_SOCKET)
        {   zprintf
            (   TEXTPEN_NET,
                LLL(
                    MSG_NET_NOCREATESERVER,
                    "Can't create server socket!\n"
            )   );
            continue;
        }

        if (setsockopt(LSocket[i], SOL_SOCKET, SO_REUSEADDR, (char*) &Reuse, sizeof(Reuse)) < 0)
        {   DISCARD CloseSocket(LSocket[i]);
            LSocket[i] = INVALID_SOCKET;
            while (--i >= 0)
            {   if (LSocket[i] != INVALID_SOCKET)
                {   DISCARD CloseSocket(LSocket[i]);
                    // LSocket[i] = INVALID_SOCKET;
            }   }
            zprintf(TEXTPEN_NET, "Can't reuse address!\n");
            return;
        }

        // Bind listening socket
        if (bind(LSocket[i], AI->ai_addr, (int) AI->ai_addrlen) == SOCKET_ERROR)
        {   CloseSocket(LSocket[i]);
            LSocket[i] = INVALID_SOCKET;
            zprintf
            (   TEXTPEN_NET,
                LLL(
                    MSG_NET_NOBINDSOCKET,
                    "Can't bind server socket!\n"
            )   );
            continue;
        }
        // Make listening socket non-blocking
        J = 1;
        if (IoctlSocket(LSocket[i], (long) FIONBIO, &J) < 0)
        {   DISCARD CloseSocket(LSocket[i]);
            LSocket[i] = INVALID_SOCKET;
            while (--i >= 0)
            {   if (LSocket[i] != INVALID_SOCKET)
                {   DISCARD CloseSocket(LSocket[i]);
                    // LSocket[i] = INVALID_SOCKET;
            }   }
            zprintf
            (   TEXTPEN_NET,
                LLL(
                    MSG_NET_NOUNBLOCKSOCKET,
                    "Can't unblock server socket!\n"
            )   );
            return;
        }
        if (listen(LSocket[i], 1) == SOCKET_ERROR)
        {   CloseSocket(LSocket[i]);
            LSocket[i] = INVALID_SOCKET;
            zprintf
            (   TEXTPEN_NET,
                LLL(
                    MSG_NET_NOLISTEN,
                    "Can't listen!\n"
            )   );
            continue;
        }

        i++;
    }

    freeaddrinfo(AddrInfo);

    if (i == 0)
    {   zprintf(TEXTPEN_NET, "Can't serve on any address!\n");
        return;
    }
    NumSocks = i;

    connected = NET_LISTENING;
    settitle();
    zprintf
    (   TEXTPEN_NET,
        LLL(
            MSG_NET_LISTENING,
            "Listening...\n"
    )   );

    lockgui();
    aborting = FALSE;
    Socket = INVALID_SOCKET;
    if (listen_open()) // always returns TRUE on IBM anyway
    {   do
        {   // Process all messages
            clearmsgs();
            for (i = 0; i < NumSocks; i++)
            {   if (LSocket[i] != INVALID_SOCKET)
                {   FromLength = sizeof(From);
                    Socket = accept(LSocket[i], (LPSOCKADDR) &From, &FromLength);
                    if (Socket >= 0)
                    {   break; // important!
        }   }   }   }
        while (Socket == INVALID_SOCKET && !aborting);
    }

    listen_close();
    connected = NET_OFF;

    for (i = 0; i < NumSocks; i++)
    {   if (LSocket[i] != INVALID_SOCKET)
        {   DISCARD CloseSocket(LSocket[i]);
            // LSocket[i] = INVALID_SOCKET;
    }   }

    clearkybd();
    unlockgui();

    // Client failed to connect
    if (Socket == INVALID_SOCKET)
    {   zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_ABORTED,
                "Aborted by user!\n"
        )   );
        return;
    }

    J = 0;
    if (IoctlSocket(Socket, (long) FIONBIO, &J) < 0)
    {   DISCARD CloseSocket(Socket);
        Socket = INVALID_SOCKET;
        zprintf(TEXTPEN_NET, "Can't set blocking socket!\n");
        return;
    }
    connected = NET_SERVER;

    if (getnameinfo((LPSOCKADDR) &From, FromLength, hostname, sizeof(hostname), NULL, 0, NI_NUMERICHOST) != 0)
    {   strcpy(hostname, "<unknown>");
    }
    zprintf
    (   TEXTPEN_NET,
        LLL
        (   MSG_NET_SERVERCONNECTED,
            "The client at %s has successfully connected to your server!\n"
        ),
        hostname
    );
}

EXPORT void ConnectAsClient_IPv6(const char* Server)
{   ADDRINFO           Hints;
    ADDRINFO          *AddrInfo,
                      *AI;
    TEXT               netportstr[5 + 1];
    unsigned long      J;

    NetClose();

    // Look up server address
    memset(&Hints, 0, sizeof(Hints));
    Hints.ai_family   = PF_UNSPEC;
    Hints.ai_socktype = SOCK_STREAM;
    sprintf(netportstr, "%d", (int) netport);
    if ((getaddrinfo(Server, netportstr, &Hints, &AddrInfo)))
    {   zprintf
        (   TEXTPEN_NET,
            (STRPTR) LLL(
                MSG_NET_NOGETHOSTNAME,
                "Can't get hostname!\n"
        )   );
        return;
    } // implied else

    // Try each address getaddrinfo returned, until we find one to which
    // we can successfully connect.
    for (AI = AddrInfo; AI != NULL; AI = AI->ai_next)
    {   // Open a socket with the correct address family for this address

        Socket = socket(AI->ai_family, SOCK_STREAM, AI->ai_protocol);
        if (Socket == INVALID_SOCKET)
        {   continue;
        } // implied else

        if (connect(Socket, AI->ai_addr, (int) AI->ai_addrlen) != SOCKET_ERROR)
        {   break; // success
        } // implied else

        DISCARD CloseSocket(Socket);
        Socket = INVALID_SOCKET;
    }

    // We are done with the address info chain, so we can free it
    freeaddrinfo(AddrInfo);

    if (AI == NULL)
    {   zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOCONNECTCLIENT,
                "Can't connect as client!\n"
        )   );
        return;
    } // implied else

    J = 0;
    if (IoctlSocket(Socket, (long) FIONBIO, &J) < 0)
    {   DISCARD CloseSocket(Socket);
        Socket = INVALID_SOCKET;
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOBLOCKCLIENT,
                "Can't block client socket!\n"
        )   );
        return;
    }

    connected = NET_CLIENT;
    zprintf
    (   TEXTPEN_NET,
        LLL(
            MSG_NET_CLIENTCONNECTED,
            "Successfully connected as client!\n"
    )   );
}
#endif // WIN32

EXPORT void help_update(FLAG quiet)
{   double             oldver,
                       newver;
    STRPTR             message;
    int                i, j,
                       length;
    char               ip[15 + 1]; // enough for "208.115.246.164"
    TEXT               tempstring[80 + 1];
    struct sockaddr_in INetSocketAddr;
    SOCKET             hSocket;
#ifndef __amigaos4__
    struct hostent*    HostAddr;
    struct in_addr**   addr_list;
#endif

#ifdef AMIGA
    // assert(SocketBase);
#endif

    sound_off(FALSE);
    busypointer();

#ifdef __amigaos4__
    strcpy(ip, "216.245.218.214"); // was 208.115.246.164
#else
    HostAddr = gethostbyname((const UBYTE*) "amigan.1emu.net");
    if (HostAddr)
    {   // Cast the h_addr_list to in_addr, since h_addr_list also has the IP address in long format only
        addr_list = (struct in_addr**) HostAddr->h_addr_list;
        for (i = 0; addr_list[i] != NULL; i++)
        {
#ifdef __MORPHOS__
            strcpy(ip, Inet_NtoA(addr_list[i]->s_addr));
#else
            strcpy(ip, (char*) Inet_NtoA(*addr_list[i]));
#endif
    }   }
    else
    {   strcpy(ip, "216.245.218.214"); // was 208.115.246.164
    }
#endif

#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "Checking for update at %s...\n", ip);
#endif

    hSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (hSocket == -1)
    {   normalpointer();
        say("Socket allocation failed!");
        return;
    }

    INetSocketAddr.sin_family      = AF_INET;
#ifdef WIN32
    INetSocketAddr.sin_port        = htons(80); // HTTP
#endif
#ifdef AMIGA
    INetSocketAddr.sin_len         = 16; // sizeof(INetSocketAddr)
    INetSocketAddr.sin_port        = 80; // HTTP
#endif
#ifdef __MORPHOS__
    INetSocketAddr.sin_addr.s_addr = (long unsigned int) inet_addr((const unsigned char*) ip);
#else
    INetSocketAddr.sin_addr.s_addr =                     inet_addr(                       ip);
#endif
    for (i = 0; i < 8; i++)
    {   INetSocketAddr.sin_zero[i] = 0;
    }

#ifdef __amigaos4__
    if (connect(hSocket, (      struct sockaddr*) &INetSocketAddr, 16) == -1)
#else
    if (connect(hSocket, (const struct sockaddr*) &INetSocketAddr, 16) == -1)
#endif
    {   DISCARD CloseSocket(hSocket);
        normalpointer();
        say("Socket connection failed!");
        return;
    }

#ifdef WIN32
    message = "GET /releases/wa.txt HTTP/1.1\r\nHost: amigan.1emu.net:80\r\n\r\n";
#endif
#ifdef AMIGA
    #ifdef __MORPHOS__
        message = "GET /releases/aa-mos.txt HTTP/1.1\r\nHost: amigan.1emu.net:80\r\n\r\n";
    #else
        #ifdef __amigaos4__
            message = "GET /releases/aa-os4.txt HTTP/1.1\r\nHost: amigan.1emu.net:80\r\n\r\n";
        #else
            message = "GET /releases/aa-os3.txt HTTP/1.1\r\nHost: amigan.1emu.net:80\r\n\r\n";
        #endif
    #endif
#endif

#ifdef __MORPHOS__
    if (send(hSocket, (const UBYTE*) message, (int) strlen((const char*) message), 0) < 0)
#else
    if (send(hSocket, (      STRPTR) message, (int) strlen(              message), 0) < 0)
#endif
    {   DISCARD CloseSocket(hSocket);
        normalpointer();
        say("Can't send query to server!");
        return;
    }

    length = (int) recv(hSocket, replystring, sizeof(replystring) - 1, 0);
    if (length < 0)
    {   DISCARD CloseSocket(hSocket);
        normalpointer();
        say("Can't receive response from server!");
        return;
    } else
    {   replystring[length] = EOS;
    }

    // assert(SocketBase);
    // assert(hSocket != -1);
    DISCARD CloseSocket(hSocket);
    // hSocket = -1;
    normalpointer();

    length = (int) strlen((const char*) replystring);
    i = length - 4;
    j = length;
    while (i >= 0)
    {   if (replystring[i] == CR && replystring[i + 1] == LF && replystring[i + 2] == CR && replystring[i + 3] == LF)
        {   j = i + 4;
            break;
        } else
        {   i--;
    }   }

    if (j == length)
    {   say("Invalid response from server!");
        return;
    } elif (replystring[j] == 239 && replystring[j + 1] == 187 && replystring[j + 2] == 191) // because sometimes it is prepended with "﻿"
    {   j += 3; // skip crap
    }

    if (replystring[j] < '0' || replystring[j] > '9')
    {   say("Can't download version file!");
        return;
    }

#ifdef WIN32
    oldver = zatof(DECIMALVERSION);
    newver = zatof(&replystring[j]);
#endif
#ifdef AMIGA
    oldver = atof(DECIMALVERSION);
    newver = atof((const char*) &replystring[j]);
#endif

#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "V%.2f vs. V%.2f\n", (float) oldver, (float) newver);
#endif
    if (newver > oldver)
    {
#ifdef WIN32
        sprintf(        tempstring, "WinArcadia %.2f %s!", (float) newver, LLL(MSG_UPDATE_YES, "is available")); // we would prefer eg. 25.0 instead of 25.00
#endif
#ifdef AMIGA
        sprintf((char*) tempstring, "AmiArcadia %.2f %s!", (float) newver, LLL(MSG_UPDATE_YES, "is available")); // we would prefer eg. 25.0 instead of 25.00
#endif
        say((STRPTR) tempstring);
        openurl("http://amigan.1emu.net/releases/#amiarcadia");
    } elif (!quiet)
    {   saymessage(LLL(MSG_UPDATE_NO, "You are up to date."));
}   }

// MODULE CODE------------------------------------------------------------

MODULE void ConnectAsClient_IPv4(const char* Server)
{   struct hostent*    Host;
    struct sockaddr_in Addr;
#ifdef WIN32
    unsigned long      J;
#endif
#ifdef AMIGA
    char               J;

    if (!SocketBase)
    {   return;
    }
#endif

    NetClose();

    // Look up server address
#ifdef __MORPHOS__
    Host = gethostbyname((const UBYTE*) Server);
#else
    Host = gethostbyname((STRPTR) Server);
#endif

    if
    (   !Host
     || Host->h_addrtype != AF_INET
     || Host->h_length != sizeof(Addr.sin_addr)
     || !Host->h_addr_list
     || !Host->h_addr_list[0]
    )
    {   zprintf
        (   TEXTPEN_NET,
            (STRPTR)LLL(
                MSG_NET_NOGETHOSTNAME,
                "Can't get hostname!\n"
        )   );
        return;
    } // implied else

    // Set fields of the address structure
    memset(&Addr, 0, sizeof(Addr));
    memcpy(&Addr.sin_addr, Host->h_addr_list[0], sizeof(Addr.sin_addr));
    Addr.sin_family = AF_INET;
    Addr.sin_port   = htons(netport);

    // Open a socket
    if ((Socket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET)
    {   zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOCREATECLIENT,
                "Can't create client socket!\n"
        )   );
        return;
    } // implied else

    // Connecting...

#ifdef __amigaos4__
    if (connect(Socket, (      struct sockaddr*) &Addr,             sizeof(Addr)) < 0)
#else
    if (connect(Socket, (const struct sockaddr*) &Addr, (LONG     ) sizeof(Addr)) < 0)
#endif
    {   DISCARD CloseSocket(Socket);
        Socket = INVALID_SOCKET;
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOCONNECTCLIENT,
                "Can't connect as client!\n"
        )   );
        return;
    } // implied else

    J = 0;
    if (IoctlSocket(Socket, (long) FIONBIO, &J) < 0)
    {   DISCARD CloseSocket(Socket);
        Socket = INVALID_SOCKET;
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOBLOCKCLIENT,
                "Can't block client socket!\n"
        )   );
        return;
    }

    connected = NET_CLIENT;
    zprintf
    (   TEXTPEN_NET,
        LLL(
            MSG_NET_CLIENTCONNECTED,
            "Successfully connected as client!\n"
    )   );
}

MODULE void ActAsServer_IPv4(void)
{   int                i;
    SOCKET             LSocket;
    struct hostent*    Host;
    struct in_addr     addr;
    struct sockaddr_in From;
#ifdef WIN32
    unsigned long      J;
    int                FromLength,
                       Reuse = 1;
#endif
#ifdef AMIGA
    char               J;
    #ifdef __amigaos4__
        socklen_t      FromLength;
    #else
        long           FromLength;
    #endif

    if (!SocketBase)
    {   return;
    }
#endif

    NetClose();

    // Get local hostname
    if (gethostname((STRPTR) hostname, (int) sizeof(hostname)) != 0)
    {   zprintf(TEXTPEN_NET, "Can't get hostname!\n");
        return;
    }
    hostname[sizeof(hostname) - 1] = '\0';
#ifdef VERBOSE
    zprintf(TEXTPEN_VERBOSE, "Hostname is %s.\n", hostname);
#endif

    // Look up address
    if
    (   !(Host = (struct hostent*) gethostbyname(hostname)) // maybe use getifaddrs(hostname) instead?
     || !(Host->h_addr_list)
     || !(Host->h_addr_list[0])
    )
    {   zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NORESOLVEHOSTNAME,
                "Can't resolve hostname!"
        )   );
        return;
    }

    for (i = 0; Host->h_addr_list[i] != 0; i++)
    {   memcpy(&addr, Host->h_addr_list[i], sizeof(struct in_addr));

#if defined(__MORPHOS__)
        sprintf
        (   (char*) hostname, "%d.%d.%d.%d",
            (int)  (addr.s_addr / 16777216),
            (int) ((addr.s_addr % 16777216) / 65536),
            (int) ((addr.s_addr %    65536) /   256),
            (int)  (addr.s_addr %      256)
        );
#else
    #ifdef __amigaos4__
        sprintf(hostname, "%s", (char*) Inet_NtoA(addr.s_addr));
    #else
        sprintf(hostname, "%s", (char*) Inet_NtoA(addr));
    #endif
#endif
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_ACTINGASSERVER,
                "Acting as server at %s on port %d...\n"
            ),
            hostname,
            (int) netport
        );
    }

    // Set fields of the address structure
    memset(&From, 0, sizeof(From));
    From.sin_addr.s_addr = htonl(INADDR_ANY);
    From.sin_family      = AF_INET;
    From.sin_port        = htons(netport);

    // Open a listening socket
    if ((LSocket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET)
    {   zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOCREATESERVER,
                "Can't create server socket!\n"
        )   );
        return;
    } // implied else

#ifdef WIN32
    if (setsockopt(LSocket, SOL_SOCKET, SO_REUSEADDR, (char*) &Reuse, sizeof(Reuse)) < 0)
    {   DISCARD CloseSocket(LSocket);
        zprintf(TEXTPEN_NET, "Can't reuse address!\n");
        return;
    }
#endif

    // Bind listening socket
    if (bind(LSocket, (struct sockaddr*) &From, sizeof(From)) < 0)
    {   DISCARD CloseSocket(LSocket);
        // LSocket = INVALID_SOCKET;
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOBINDSOCKET,
                "Can't bind server socket!\n"
        )   );
        return;
    } // implied else

    // Make listening socket non-blocking
    J = 1;
    if (IoctlSocket(LSocket, (long) FIONBIO, &J) < 0)
    {   DISCARD CloseSocket(LSocket);
        // LSocket = INVALID_SOCKET;
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOUNBLOCKSOCKET,
                "Can't unblock server socket!\n"
        )   );
        return;
    }

    // Listen for one client
    if (listen(LSocket, 1) < 0)
    {   DISCARD CloseSocket(LSocket);
        // LSocket = INVALID_SOCKET;
        zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_NOLISTEN,
                "Can't listen!\n"
        )   );
        return;
    }

    connected = NET_LISTENING;
    settitle();
    zprintf
    (   TEXTPEN_NET,
        LLL(
            MSG_NET_LISTENING,
            "Listening...\n"
    )   );

#ifdef AMIGA
    lowerpri();
#endif

    lockgui();
    aborting = FALSE;
    if (listen_open())
    {   do
        {   // Process all messages
            FromLength = sizeof(From);
#ifdef WIN32
            clearmsgs();
            Socket = accept(LSocket, (struct sockaddr*) &From, &FromLength);
#endif
#ifdef AMIGA
            listen_loop();
    #ifdef __amigaos4__
            Socket = accept(LSocket, (struct sockaddr*) &From, &FromLength);
    #else
            Socket = accept(LSocket, (struct sockaddr*) &From, (long*) &FromLength);
    #endif
#endif
        } while (Socket == INVALID_SOCKET && !aborting);
    }

#ifdef AMIGA
    raisepri();
#endif

    listen_close();
    connected = NET_OFF;

    DISCARD CloseSocket(LSocket);
    clearkybd();
    unlockgui();

    // Client failed to connect
    if (Socket == INVALID_SOCKET)
    {   zprintf
        (   TEXTPEN_NET,
            LLL(
                MSG_NET_ABORTED,
                "Aborted by user!\n"
        )   );
        return;
    }

   // Make accepted socket blocking
    J = 0;
    if (IoctlSocket(Socket, (long) FIONBIO, &J) < 0)
    {   DISCARD CloseSocket(Socket);
        Socket = INVALID_SOCKET;
        zprintf(TEXTPEN_NET, "Can't set blocking socket!\n");
        return;
    }

    connected = NET_SERVER;

#if defined(__MORPHOS__)
    sprintf
    (   (char*) hostname, "%d.%d.%d.%d",
        (int)  (From.sin_addr.s_addr / 16777216),
        (int) ((From.sin_addr.s_addr % 16777216) / 65536),
        (int) ((From.sin_addr.s_addr %    65536) /   256),
        (int)  (From.sin_addr.s_addr %      256)
    );
#else
    #ifdef __amigaos4__
        sprintf(hostname, "%s", (char*) Inet_NtoA(From.sin_addr.s_addr));
    #else
        sprintf(hostname, "%s", (char*) Inet_NtoA(From.sin_addr));
    #endif
#endif
    zprintf
    (   TEXTPEN_NET,
        LLL
        (   MSG_NET_SERVERCONNECTED,
            "The client at %s has successfully connected to your server!\n"
        ),
        hostname
    );
}
