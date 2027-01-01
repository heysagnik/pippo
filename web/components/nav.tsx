'use client';

import { useEffect, useState } from 'react';

const link = 'flex min-h-11 items-center rounded-[10px] px-3 text-[15px] text-ink/70 transition-colors hover:bg-ink/5 hover:text-ink';

export function Nav({ repo }: { repo: string }) {
  const [scrolled, setScrolled] = useState(false);

  useEffect(() => {
    const scroll = () => setScrolled(window.scrollY > 24);
    scroll();
    window.addEventListener('scroll', scroll, { passive: true });
    return () => window.removeEventListener('scroll', scroll);
  }, []);

  return (
    <nav
      aria-label="Main"
      className={`fixed inset-x-3 top-3 z-20 mx-auto flex items-center gap-1 rounded-2xl border py-1.5 pr-1.5 pl-3 transition-[max-width,background-color,border-color,box-shadow] duration-500 ease-[cubic-bezier(.2,.8,.2,1)] ${scrolled ? 'max-w-[640px] border-ink/10 bg-white/85 shadow-[0_12px_32px_-16px_rgb(17_17_17/.3)] backdrop-blur-md' : 'max-w-[1200px] border-transparent'}`}
    >
      <a href="#top" aria-label="pippo home" className="mr-auto flex min-h-11 items-center gap-2">
        <img src="/assets/pippo.svg" alt="" width={32} height={32} />
        <img src="/assets/wordmark-light.svg" alt="" width={58} height={24} />
      </a>
      <a href={repo} data-event="github_click" data-from="nav" className={link}>GitHub</a>
      <a href="/download" data-event="download_click" data-from="nav" className="btn-solid ml-1 inline-flex min-h-11 items-center px-4 text-sm font-medium">Download</a>
    </nav>
  );
}
