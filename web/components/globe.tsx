'use client';

import { useEffect, useRef } from 'react';

// Language, BCP 47 tag, "Hello".
const HELLOS = `Afrikaans af Hallo|Albanian sq Përshëndetje|Amharic am ሰላም|Arabic ar مرحبا|Armenian hy Բարեւ|Assamese as নমস্কাৰ|Azerbaijani az Salam|Bashkir ba Сәләм|Belarusian be Прывітанне|Bengali bn নমস্কার|Bosnian bs Zdravo|Bulgarian bg Здравейте|Burmese my မင်္ဂလာပါ|Cantonese yue 哈佬|Chinese zh 你好|Croatian hr Bok|Czech cs Ahoj|Danish da Hej|Dutch nl Hallo|English en Hello|Estonian et Tere|Finnish fi Hei|French fr Bonjour|Georgian ka გამარჯობა|German de Guten Tag|Greek el Γεια σου|Gujarati gu નમસ્તે|Hebrew he שלום|Hindi hi नमस्ते|Hungarian hu Szia|Icelandic is Halló|Indonesian id Halo|Italian it Ciao|Japanese ja こんにちは|Kannada kn ನಮಸ್ಕಾರ|Kazakh kk Сәлем|Khmer km សួស្តី|Korean ko 안녕하세요|Kurdish ku Silav|Kyrgyz ky Салам|Lao lo ສະບາຍດີ|Latvian lv Sveiki|Lithuanian lt Labas|Macedonian mk Здраво|Malay ms Helo|Malayalam ml നമസ്കാരം|Marathi mr नमस्कार|Mongolian mn Сайн уу|Norwegian no Hei|Odia or ନମସ୍କାର|Persian fa سلام|Polish pl Cześć|Portuguese pt Olá|Punjabi pa ਸਤ ਸ੍ਰੀ ਅਕਾਲ|Romanian ro Salut|Russian ru Привет|Serbian sr Ћао|Sinhala si ආයුබෝවන්|Slovak sk Ahoj|Slovenian sl Živjo|Spanish es Hola|Swedish sv Hej|Tajik tg Салом|Tamil ta வணக்கம்|Tatar tt Исәнмесез|Telugu te నమస్కారం|Thai th สวัสดี|Turkish tr Merhaba|Turkmen tk Salam|Ukrainian uk Привіт|Urdu ur ہیلو|Uzbek uz Salom|Vietnamese vi Xin chào`
  .split('|')
  .map((entry) => {
    const [name, lang, ...hello] = entry.split(' ');
    return { name, lang, hello: hello.join(' ') };
  });

// Evenly spread over a sphere; 29 is coprime with 73, so neighbours in the list sit apart.
const POINTS = HELLOS.map((_, i) => {
  const y = 1 - (2 * (((i * 29) % HELLOS.length) + 0.5)) / HELLOS.length;
  return { y, ring: Math.sqrt(1 - y * y), angle: i * 2.39996 };
});

function place(i: number, turn: number) {
  const { y, ring, angle } = POINTS[i];
  const x = Math.sin(angle + turn) * ring;
  const depth = (Math.cos(angle + turn) * ring + 1) / 2;
  return {
    transform: `translate(-50%, -50%) translate(calc(var(--r) * ${x.toFixed(3)}), calc(var(--r) * ${(y * 0.95).toFixed(3)})) scale(${(0.65 + depth * 0.55).toFixed(2)})`,
    opacity: Number((0.03 + depth ** 3 * 0.97).toFixed(2)),
    zIndex: Math.round(depth * 100),
  };
}

export function Globe() {
  const ref = useRef<HTMLUListElement>(null);

  useEffect(() => {
    const globe = ref.current;
    if (!globe || window.matchMedia('(prefers-reduced-motion: reduce)').matches) return;
    const words = Array.from(globe.children) as HTMLElement[];
    let turn = 0, frame = 0;
    const draw = () => {
      turn += 0.004;
      words.forEach((word, i) => Object.assign(word.style, place(i, turn)));
      frame = requestAnimationFrame(draw);
    };
    const observer = new IntersectionObserver(([entry]) => {
      cancelAnimationFrame(frame);
      if (entry.isIntersecting) draw();
    });
    observer.observe(globe);
    return () => {
      observer.disconnect();
      cancelAnimationFrame(frame);
    };
  }, []);

  return (
    <div className="@container relative">
      <svg aria-hidden="true" viewBox="-100 -100 200 200" className="absolute top-1/2 left-1/2 size-[min(360px,92cqw)] -translate-x-1/2 -translate-y-1/2 text-ink/10" fill="none" stroke="currentColor" vectorEffect="non-scaling-stroke">
        <circle r="99" />
        <ellipse rx="66" ry="99" />
        <ellipse rx="28" ry="99" />
        <ellipse rx="99" ry="34" />
        <path d="M-99 0H99" />
      </svg>
      <ul ref={ref} aria-label="Hello in 73 languages" className="relative h-[360px] [--r:min(170px,40cqw)]">
        {HELLOS.map(({ name, lang, hello }, i) => (
          <li key={name} title={name} style={place(i, 0)} className="absolute top-1/2 left-1/2 rounded px-1 text-sm whitespace-nowrap md:text-base">
            <span lang={lang} dir="auto">{hello}</span>
            <span className="sr-only"> ({name})</span>
          </li>
        ))}
      </ul>
    </div>
  );
}
