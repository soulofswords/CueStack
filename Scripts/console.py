"""Send demo ArtDMX only to the local Unreal listener. Stop with Ctrl+C."""
import socket, struct, time, argparse
from show import CUE_STACK

def packet(frame, seq):
    return struct.pack('<8sH', b'Art-Net\0', 0x5000) + struct.pack('>HBB',14,seq,0) + struct.pack('<H',1) + struct.pack('>H',512) + bytes(frame)

if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('--cue', type=int, choices=range(1,7), help='hold one cue instead of cycling')
    args.add_argument('--seconds', type=float, default=0)
    opts = args.parse_args()
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        seq, start, prev = 1,time.monotonic(),None
        try:
            while True:
                elapsed = time.monotonic()-start
                if opts.seconds and elapsed>=opts.seconds: break
                i = opts.cue-1 if opts.cue else int(elapsed/6)%6
                if prev!=i:
                    print('Q',i+1,CUE_STACK[i][1],flush=True)
                    prev=i
                sock.sendto(packet(CUE_STACK[i][-1],seq),('127.0.0.1',6454))
                seq=seq%255+1
                time.sleep(.04)
        except KeyboardInterrupt:
            pass
