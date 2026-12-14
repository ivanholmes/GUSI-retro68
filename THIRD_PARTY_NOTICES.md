# Third-party notices

This repository preserves files from the original GUSI 2 distribution. The
GUSI User License in `LICENSE` covers GUSI itself; the following notices cover
third-party material retained in the upstream source tree.

## BSD-derived headers

Many headers under `include/` are adapted from BSD 4.4 headers and retain their
original copyright and license notices. They are distributed under the
following terms (see the individual header files for exact copyright years and
notices):

> Copyright (c) 1982, 1986, 1989, 1991, 1993, 1994
> The Regents of the University of California. All rights reserved.
>
> Redistribution and use in source and binary forms, with or without
> modification, are permitted provided that the following conditions are met:
>
> 1. Redistributions of source code must retain the above copyright notice,
>    this list of conditions and the following disclaimer.
> 2. Redistributions in binary form must reproduce the above copyright notice,
>    this list of conditions and the following disclaimer in the documentation
>    and/or other materials provided with the distribution.
> 3. Neither the name of the University nor the names of its contributors may
>    be used to endorse or promote products derived from this software without
>    specific prior written permission.
>
> THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND ANY
> EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
> WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
> DISCLAIMED. IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE FOR ANY
> DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
> (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
> LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
> ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
> (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
> THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

The Berkeley advertising clause was deleted from these files on 22 July 1999
(see the note in each header).

## Apple Appearance SDK

`GUSIConfig/Assertions.c` carries the following notice from the original GUSI
tree:

> Contains: Assertion routines.
> Version: Appearance 1.0 SDK
> Copyright: © 1997 by Apple Computer, Inc., all rights reserved.

It is preserved unchanged from upstream GUSI 2 and is not built by the Retro68
port.

## Original prebuilt MPW glue libraries

`src/GUSIMPWGlue.68K.LIb` and `src/GUSIMPWGlue.SC.Lib` are prebuilt binary
libraries preserved from the original GUSI 2 distribution. They are not built
or used by the Retro68 port.
