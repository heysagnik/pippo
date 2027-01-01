'use client';

import { useEffect, useState } from 'react';
import { Pill } from './wave';

type Box = {
  app: string;
  icon: string;
  meta: string;
  title?: string;
  body?: string;
  says: string;
  action: string;
  mono?: boolean;
  /** Centre and size on a wide screen, then the centre on a narrow one, in percent of the hero. */
  x: number;
  y: number;
  s: number;
  mx: number;
  my: number;
  rz: number;
  ry: number;
  far?: boolean;
};

const BOXES: Box[] = [
  { app: 'OpenCode', icon: 'opencode', meta: '~/code/pippo', says: 'Add a test for the paste policy, then run the whole suite.', action: 'Run', x: 13, y: 27, s: 1, mx: 0, my: 15, rz: -7, ry: 20 },
  { app: 'Gmail', icon: 'gmail', meta: 'now', title: 'Re: release notes', body: 'Can you send them today?', says: 'Yes, you will have them by five. I am adding the last fix now.', action: 'Send', x: 87, y: 29, s: 1, mx: 100, my: 13, rz: 7, ry: -22 },
  { app: 'Slack', icon: 'slack', meta: '#design · now', title: 'Rae', body: 'Are we still on for three?', says: 'Yes, three works. I will bring the notes.', action: 'Send', x: 15, y: 73, s: 0.95, mx: 0, my: 87, rz: 5, ry: 18 },
  { app: 'GitHub', icon: 'github', meta: 'pippo · #61', title: 'Indicator hides behind the taskbar', says: 'I can reproduce this on two screens. Looking into it.', action: 'Comment', x: 85, y: 74, s: 0.95, mx: 100, my: 90, rz: -6, ry: -18 },
  { app: 'Calendar', icon: 'calendar', meta: '9:00 – 9:30', title: 'Launch sync', says: 'Running five minutes late, please start without me.', action: 'Accept', x: 69, y: 15, s: 0.66, mx: 62, my: 5, rz: -5, ry: -14, far: true },
  { app: 'PowerShell', icon: 'powershell', meta: '~/pippo', says: 'git commit -m "fix the export path"', action: 'Enter', mono: true, x: 31, y: 15, s: 0.66, mx: 38, my: 5, rz: 4, ry: 14, far: true },
  { app: 'WhatsApp', icon: 'whatsapp', meta: 'Maa', body: 'Khana khaya?', says: 'Haan, abhi khaya. Raat ko phone karta hoon.', action: 'Send', x: 33, y: 91, s: 0.7, mx: 38, my: 96, rz: -4, ry: 12, far: true },
  { app: 'Notion', icon: 'notion', meta: 'Today', title: 'Groceries', says: 'Coffee beans, oat milk, and two lemons.', action: 'Save', x: 67, y: 92, s: 0.7, mx: 62, my: 96, rz: 4, ry: -12, far: true },
];

const PHASES = { listening: 1800, transcribing: 700, typed: 2200 };

export function Hero({ repo }: { repo: string }) {
  const [active, setActive] = useState(0);
  const [phase, setPhase] = useState<keyof typeof PHASES>('listening');
  const [calm, setCalm] = useState(false);
  const [shown, setShown] = useState(BOXES.length);

  useEffect(() => {
    const wide = window.matchMedia('(min-width: 1024px)');
    const still = window.matchMedia('(prefers-reduced-motion: reduce)');
    const update = () => {
      setShown(wide.matches ? BOXES.length : 4);
      setCalm(still.matches);
    };
    update();
    const queries = [wide, still];
    queries.forEach((query) => query.addEventListener('change', update));
    return () => queries.forEach((query) => query.removeEventListener('change', update));
  }, []);

  const current = active % shown;

  useEffect(() => {
    if (calm) return;
    const timer = window.setTimeout(() => {
      if (phase === 'listening') return setPhase('transcribing');
      if (phase === 'transcribing') return setPhase('typed');
      setActive((current + 1) % shown);
      setPhase('listening');
    }, PHASES[phase]);
    return () => window.clearTimeout(timer);
  }, [calm, phase, current, shown]);

  return (
    <header
      id="top"
      className="relative isolate flex h-[max(780px,100svh)] flex-col overflow-hidden bg-canvas [--k:.56] sm:[--k:.68] lg:[--k:.8] xl:[--k:1]"
    >
      <div className="pointer-events-none absolute inset-x-0 top-1/2 z-10 mx-auto flex max-w-[660px] -translate-y-1/2 flex-col items-center gap-5 px-5 text-center *:pointer-events-auto md:gap-6">
        <h1 className="text-6xl leading-[.95] font-normal tracking-[-0.04em] text-balance md:text-[5rem] xl:text-[6rem]">
          {'Talk instead of typing'.split(' ').map((word, w) => (
            <span key={w}><span className="rise" style={{ animationDelay: `${w * 110}ms` }}>{word}</span> </span>
          ))}
        </h1>
        <p className="max-w-[44ch] text-lg text-pretty text-ink/70 md:text-xl">
          Hold Left Alt and talk. pippo types it into the app you are in, and your voice never leaves your computer.
        </p>
        <div className="flex w-full flex-col justify-center gap-3 sm:w-auto sm:flex-row">
          <a href="/download" data-event="download_click" data-from="hero" className="inline-flex min-h-13 items-center justify-center btn-solid px-7 font-medium">Download for Windows</a>
          <a href={repo} data-event="github_click" data-from="hero" className="inline-flex min-h-13 items-center justify-center btn-soft px-7 font-medium">View on GitHub</a>
        </div>
        <p className="text-sm text-muted">Free and open source. On Windows now, with macOS and Linux coming</p>
      </div>

      <ul aria-label="pippo dictating into different apps" className="pointer-events-none absolute inset-0">
        {BOXES.map((box, i) => {
          const on = i === current;
          const text = calm || (on && phase === 'typed') ? box.says : '';
          return (
            <li
              key={box.app}
              style={{ '--x': `${box.x}%`, '--y': `${box.y}%`, '--mx': `${box.mx}%`, '--my': `${box.my}%`, '--s': box.s } as React.CSSProperties}
              className={`float-place ${on ? 'z-[5]' : ''} ${i >= 4 ? 'hidden lg:block' : ''}`}
            >
              <div
                className="float-drift"
                style={{ '--rz': `${box.rz}deg`, '--ry': `${box.ry}deg`, animationDuration: `${6 + (i % 4) * 0.9}s`, animationDelay: `${i * -1.3}s` } as React.CSSProperties}
              >
                <div
                  className={`rounded-2xl border bg-white p-3.5 text-sm shadow-[0_24px_48px_-24px_rgb(17_17_17/.28)] transition-[translate,scale,opacity,border-color,filter] duration-700 ease-[cubic-bezier(.3,1.4,.5,1)] ${on && !calm ? '-translate-y-3 scale-110 border-accent' : 'border-ink/10'} ${!on && !calm ? (box.far ? 'opacity-50 blur-[2px]' : 'opacity-75') : ''}`}
                >
                  <p className="flex items-center gap-2">
                    <span aria-hidden="true" className={`grid size-7 shrink-0 place-items-center overflow-hidden rounded-md ${box.icon === 'github' ? 'bg-white p-0.5' : ''}`}><img src={`/assets/apps/${box.icon}.svg`} alt="" className="max-h-6 max-w-6 object-contain" /></span>
                    <b>{box.app}</b>
                    <span className="truncate text-muted">{box.meta}</span>
                  </p>
                  {box.title && <p className="mt-2 font-medium">{box.title}</p>}
                  {box.body && <p className="text-ink/70">{box.body}</p>}
                  <div className="mt-3 rounded-xl border border-ink/10 bg-ink/5 p-3">
                    <p className={`min-h-10 wrap-anywhere ${box.mono ? 'font-mono text-[13px]' : ''}`}>
                      {text && text.split(' ').map((word, w) => (
                        <span key={w}><span className={calm ? '' : 'word'} style={{ animationDelay: `${w * 55}ms` }}>{word}</span> </span>
                      ))}
                      {on && <span aria-hidden="true" className="ml-px inline-block h-[1.1em] w-0.5 bg-accent align-[-.2em]" />}
                      {!text && !on && <span className="text-muted">Type here…</span>}
                    </p>
                    <p aria-hidden="true" className="mt-1 text-right">
                      <span className="inline-block rounded-lg bg-ink/5 px-3 py-1 font-medium text-ink/70">{box.action}</span>
                    </p>
                  </div>
                </div>
                <div className={`relative -mt-2 flex justify-center transition-opacity ${on && !calm && phase !== 'typed' ? 'opacity-100' : 'opacity-0'}`}>
                  <Pill moving={on && !calm && phase === 'listening'} busy={on && !calm && phase === 'transcribing'} />
                </div>
              </div>
            </li>
          );
        })}
      </ul>
    </header>
  );
}
