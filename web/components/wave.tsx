'use client';

import { useEffect, useRef } from 'react';

// The app's recording indicator (ui/hud.blood), in points.
const LISTENING_W = 112;
const BUSY_W = 76;
const H = 26;
const SLICE = 0.04;
const KEPT = 48;
const LINE_W = 1.5;
const PITCH = 3;
const HIGH = 20;
const INSET = 7;
const FADE = 12;
const RANGE_DB = 28;
const QUIET_DB = -38;
const FORGET_DB = 0.12;
const BEHIND = 1.5;
const SWEEP = 1.8;
const PIXELS = 4;

const clamp = (x: number) => Math.min(Math.max(x, 0), 1);

function voice(t: number) {
  if (t % 2.6 > 2.1) return -60;
  const syllable = Math.abs(Math.sin(t * 11) * Math.sin(t * 3.7 + 1));
  return -46 + 30 * syllable + Math.random() * 8;
}

export function Pill({ moving, busy = false }: { moving: boolean; busy?: boolean }) {
  const pill = useRef<HTMLSpanElement>(null);
  const canvas = useRef<HTMLCanvasElement>(null);
  const wave = useRef({ levels: new Array<number>(KEPT).fill(0), count: 0, head: 0, loudest: QUIET_DB });

  useEffect(() => {
    const box = pill.current;
    const c = canvas.current?.getContext('2d');
    if (!box || !c) return;
    const calm = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
    const w = wave.current;
    let frame = 0, last = 0, pending = 0, heard = 0;

    const hear = () => {
      heard += SLICE;
      const db = voice(heard);
      w.loudest = Math.max(db, w.loudest - FORGET_DB, QUIET_DB);
      const part = clamp(1 + (db - w.loudest) / RANGE_DB);
      w.levels[w.count % KEPT] = part ** 3;
      w.count += 1;
    };
    if (!w.count) {
      for (let i = 0; i < KEPT; i++) hear();
      w.head = w.count - BEHIND;
    }

    const draw = (time: number) => {
      const seconds = last ? Math.min((time - last) / 1000, 0.1) : 0;
      last = time;
      if (moving) {
        for (pending += seconds; pending >= SLICE; pending -= SLICE) hear();
        const pace = Math.max(1 + 0.5 * (w.count - w.head - BEHIND), 0);
        w.head = Math.min(w.head + (pace * seconds) / SLICE, w.count);
      }

      const width = box.offsetWidth;
      const room = width - 2 * INSET;
      const start = (LISTENING_W - room) / 2;
      const dim = clamp((LISTENING_W - width) / (LISTENING_W - BUSY_W));
      const phase = time / 1000 / SWEEP;
      const light = (1.6 * (phase % 1) - 0.3) * room;
      const ink = (x: number, bright: number) => {
        const ends = clamp(Math.min(x, room - x) / FADE);
        const near = Math.max(1 - Math.abs(x - light) / (0.3 * room), 0);
        const lit = 0.45 + 0.55 * near * near * (3 - 2 * near);
        return `rgb(245 245 245 / ${ends * bright * (1 + (lit - 1) * dim)})`;
      };

      c.setTransform(PIXELS, 0, 0, PIXELS, 0, 0);
      c.clearRect(0, 0, LISTENING_W, H);
      const steps = Math.floor(room / 2);
      const step = room / steps;
      for (let i = 0; i < steps; i++) {
        c.fillStyle = ink(step * (i + 0.5), 0.4);
        c.fillRect(start + step * i, H / 2 - 0.5, step, 1);
      }
      c.lineWidth = LINE_W;
      c.lineCap = 'round';
      for (let back = 0; back < Math.min(w.count, KEPT); back++) {
        const slice = w.count - 1 - back;
        const x = room - (w.head - slice - 0.5) * PITCH;
        const half = (HIGH * w.levels[slice % KEPT] - LINE_W) / 2;
        if (x <= 0 || x >= room || half <= 0) continue;
        c.strokeStyle = ink(x, 1);
        c.beginPath();
        c.moveTo(start + x, H / 2 - half);
        c.lineTo(start + x, H / 2 + half);
        c.stroke();
      }
      if (!calm && (moving || busy)) frame = requestAnimationFrame(draw);
    };

    const observer = new IntersectionObserver(([entry]) => {
      cancelAnimationFrame(frame);
      last = 0;
      if (entry.isIntersecting) frame = requestAnimationFrame(draw);
    });
    observer.observe(box);
    return () => {
      observer.disconnect();
      cancelAnimationFrame(frame);
    };
  }, [moving, busy]);

  return (
    <span aria-hidden="true" className="inline-block">
      <span
        ref={pill}
        style={{ width: busy ? BUSY_W : LISTENING_W }}
        className="relative block h-[26px] overflow-hidden rounded-full border border-[#3f3f42] bg-[#171717] transition-[width] duration-300 ease-[cubic-bezier(.3,1.3,.5,1)]"
      >
        <canvas ref={canvas} width={LISTENING_W * PIXELS} height={H * PIXELS} className="absolute -top-px left-1/2 h-[26px] w-[112px] max-w-none -translate-x-1/2" />
      </span>
    </span>
  );
}
