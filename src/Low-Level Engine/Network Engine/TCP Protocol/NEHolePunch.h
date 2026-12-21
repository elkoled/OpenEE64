// NEHolePunch: games between players behind home routers, through a rendezvous server (new unit, not in the
// original game).
//
// The original game hosts on one fixed port (33334) and a joiner sends to that port of the host's address, so a host
// behind a router has to forward the port. With hole punching the host and the joiner each tell a rendezvous server
// where they are, the server tells each the other's public address, and the host sends a few short-lived packets
// towards the joiner that open its router for the joiner's packets. The exchange is the one NeoEE's servers speak
// (its neoee.dll: the port check, the registration with the player's lobby name, the keys from the game's own socket,
// the host's packets at a low time-to-live), so a game with it on reaches NeoEE's server; any server that speaks it
// will do.
//
// It is off unless the lobby's settings (WONLobby.cfg as the game reads it, a mod's lines for it included:
// ee/EEModManager.h) say
//
//     HolePunching: true
//
// and then these lines, each optional, say where and how (the defaults in brackets):
//
//     HolePunchServer: host                 [the first host of DirServer]
//     HolePunchPort: 10005                  the rendezvous service: a TCP connection and the UDP keys
//     HolePunchPortCheck: true              first ask the server whether the game port is reachable as it is
//     HolePunchPortCheckPort: 10002         ... on this port
//     HolePunchGamePort: 33334              the game port a reachable host keeps
//     HolePunchMemberPorts: 33340           the first of the ports the host shows its address to, one per player
//     HolePunchPortRange: 20                how many ports from the joiner's the host opens its router to
//     HolePunchTTL: 16                      the time-to-live of the packets that open it (NeoEE's client: 2)
//     HolePunchPortCheckTimeout: 3          seconds
//     HolePunchConfirmationTimeout: 5
//     HolePunchDataTimeout: 7               ... also how long the host keeps opening the way to a joiner
//     HolePunchLog: false                   true: what happened, in HolePunch.log beside the game
//
// The host's way through its router is open only once its packets towards a joiner have passed the router, and
// the joiner sends as soon as the server tells it where the host is: whichever comes first decides. So the host
// opens the way again every half second until the game hears from the joiner (Arrived) or HolePunchDataTimeout has
// passed, rather than once as NeoEE's client does. And its packets go 16 hops, not NeoEE's 2: a phone's hotspot
// puts the carrier's router several hops out, which 2 never reaches, so a host there was never reached.
//
// The lobby's own reader stops at a key it does not know, so these lines are taken out of what it reads
// (StripSettings). Every wait on the server has a timeout: a silent server costs seconds, never the game.
#ifndef NE_HOLEPUNCH_H
#define NE_HOLEPUNCH_H

#include <stdint.h>

#include <string>

#include "platform/PlatSocket.h"

class NEHolePunch {
public:
    // A host binds through the rendezvous server only for a game hosted for the online lobby: the lobby makes its
    // game's server within one of these, saying whether it is an Internet game (EELobbyHostGame). Every other server,
    // a single player's game, a scenario, a saved game, a LAN game, is bound as the original does, with nothing sent
    // anywhere: a single player's game makes a server too, and each start of one waited on the server and registered
    // as a host there. The game's thread only
    class OnlineHost {
    public:
        explicit OnlineHost(bool inIsOnline);
        ~OnlineHost();
    };

    // The host's game socket (datagram, new, not bound yet), in place of the original's bind to the game port ->
    // true when the socket was bound here: to the game port the server found reachable, or to a free port the server
    // now knows, with a thread left that opens the router towards each joiner. false: bind as the original does.
    static bool HostBind(PlatSocket inSocket);

    // Stops and joins any hole-punch host worker attached to inSocket before the socket is closed.
    static void HostClose(PlatSocket inSocket);

    // The hosted game received a datagram from inAddress (network order): a joiner the host's thread opens the way
    // to is heard from, so the way is open and the thread stops. Cheap while no joiner is awaited; any thread.
    static void Arrived(uint32_t inAddress);

    // A joiner's game socket (datagram, new, not bound yet) for a host found by name or address -> true when hole
    // punching is on: outPort (host order) is the host's port to send to in place of the game port, and outIsBound
    // says the socket was bound here (the caller's own bind is then skipped).
    static bool JoinPort(PlatSocket inSocket, unsigned short& outPort, bool& outIsBound);

    // Takes the HolePunch... lines out of a config file's text -> true when there were any
    static bool StripSettings(std::string& ioText);
};

#endif
