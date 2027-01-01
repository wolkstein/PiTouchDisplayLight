/* The other end of a socket: stands in for recv, send and close in the source file that is included after this.
 * Without a real socket nothing waits, and the input arrives in the pieces the target chooses. */
#ifndef PTDL_FUZZ_PEER_H
#define PTDL_FUZZ_PEER_H

#include "fuzz.h"
#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static struct {
    const uint8_t * data;       /* what the peer still sends */
    size_t size;
    size_t ready;               /* this much has arrived; with nothing more, recv would wait */
    size_t piece;               /* at most this much with one recv */
    size_t filler;              /* this much of 'x' after the data */
    size_t given;               /* received by the app so far */
} peer;

static ssize_t peer_recv(int fd, void * buf, size_t n, int flags)
{
    (void)fd; (void)flags;
    if(!peer.ready) { errno = EAGAIN; return -1; }
    if(!peer.size && !peer.filler) return 0;            /* the peer has closed the connection */
    if(n > peer.ready) n = peer.ready;
    if(n > peer.piece) n = peer.piece;
    if(peer.size) {
        if(n > peer.size) n = peer.size;
        memcpy(buf, peer.data, n);
        peer.data += n;
        peer.size -= n;
    }
    else {
        if(n > peer.filler) n = peer.filler;
        memset(buf, 'x', n);
        peer.filler -= n;
    }
    peer.ready -= n;
    peer.given += n;
    return (ssize_t)n;
}

static ssize_t peer_send(int fd, const void * buf, size_t n, int flags)
{
    (void)fd; (void)flags;
    fuzz_read(buf, n);
    return (ssize_t)n;
}

#define recv(fd, buf, n, flags) peer_recv(fd, buf, n, flags)
#define send(fd, buf, n, flags) peer_send(fd, buf, n, flags)
#define close(fd) ((void)(fd), 0)

#endif
