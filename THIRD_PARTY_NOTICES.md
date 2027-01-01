# Third-party notices

## Hex

Parts of the interface and its metrics are adapted from Hex. pippo does not use Hex's
name or logo.

MIT License

Copyright (c) 2026 Christopher Langton

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## Rune

The type scale comes from Rune.

MIT License

Copyright (c) 2026 Anomaly

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## Tabler Icons

The interface icons are drawn from the path data of Tabler Icons' outline set
(https://github.com/tabler/tabler-icons).

MIT License

Copyright (c) 2020-2026 Paweł Kuna

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## tinyasr

Speech recognition and language detection come from tinyasr and its models
(https://github.com/dkaraush/tinyasr), licensed under the Apache License 2.0; the full
text is in `assets/tinyasr-LICENSE.txt`. `scripts/setup.ps1` changes it to allow 256
vocabulary phrases instead of 32, and `scripts/tinyasr.patch` makes models load faster.

## Blood

pippo is written in Blood and drawn with its interface library, which are under the MIT
License.

Copyright (c) 2026 Anomaly

## Inter

`assets/fonts/InterVariable.ttf` (https://github.com/rsms/inter) is licensed under the
SIL Open Font License 1.1; the full text is in `assets/fonts/Inter-LICENSE.txt`. `pippo.exe`
contains the font compressed, with the licence, and writes both to
`%LOCALAPPDATA%\pippo\fonts`.
pippo ships a modified copy: the shapes of the `cv03` (open six), `cv05` (l with a tail) and
`cv08` (I with serifs) features are the default ones.

## Optional downloads

pippo downloads these only when you choose them. They are not part of pippo.

- transcribe.cpp (https://github.com/handy-computer/transcribe.cpp), MIT License, with the ggml library (MIT License), miniz (MIT License) and the Silero VAD (MIT License). Its download includes their licence texts.
- llama.cpp (https://github.com/ggml-org/llama.cpp), MIT License, Copyright (c) 2023-2026 The ggml authors. Its download includes the LLVM OpenMP runtime under the Apache License 2.0 with LLVM exceptions.
- Cohere Transcribe 2 Nano by Cohere and Cohere Labs (https://huggingface.co/CohereLabs/cohere-transcribe-2.0-nano), Apache License 2.0, in the GGUF conversion by ggml-org (https://huggingface.co/ggml-org/cohere-transcribe-2.0-nano-GGUF)
- Parakeet Ultra by Moondream (https://huggingface.co/moondream/parakeet-ultra), post-trained from NVIDIA's parakeet-tdt-0.6b-v3, Creative Commons Attribution 4.0 (https://creativecommons.org/licenses/by/4.0/), quantized to GGUF by handy-computer (https://huggingface.co/handy-computer/parakeet-ultra-gguf)
- Smart tidy model (https://huggingface.co/heysagnik/smart-tidy), CC BY-NC 4.0, a fine-tune of Qwen3.5 0.8B by the Qwen team (https://huggingface.co/Qwen), Apache License 2.0
