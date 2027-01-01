'use client';

import { useEffect } from 'react';

// The pictures use the Windows typeface, as the real screens do.
const windows = 'font-[Segoe_UI,system-ui,sans-serif] text-[12px] leading-4 text-ink';
const frame = 'overflow-hidden rounded-lg border border-ink/15 bg-white shadow-[0_20px_34px_-22px_rgb(17_17_17/.45)]';

function Pointer() {
  return (
    <svg viewBox="0 0 14 20" className="pointer pointer-events-none absolute -right-3 -bottom-4 z-10 h-5 w-3.5 drop-shadow">
      <path d="M1 1v15l4-3.5 2.5 6 3-1.3-2.5-5.7H13z" fill="#fff" stroke="#111" strokeWidth="1.2" strokeLinejoin="round" />
    </svg>
  );
}

function Click({ children, className }: { children: React.ReactNode; className: string }) {
  return (
    <span className={`relative inline-block outline-2 outline-offset-2 outline-[#f59e0b] ${className}`}>
      {children}
      <Pointer />
    </span>
  );
}

function Icon({ d, className = 'size-3.5' }: { d: string; className?: string }) {
  return (
    <svg viewBox="0 0 16 16" className={`shrink-0 ${className}`} fill="none" stroke="currentColor" strokeWidth="1.2" strokeLinecap="round" strokeLinejoin="round">
      <path d={d} />
    </svg>
  );
}

const ICONS = {
  download: 'M8 2v8m-3.5-3.5L8 10l3.5-3.5M3 13.5h10',
  folder: 'M1.5 3.5h4.5l1.5 1.5h7v8h-13z',
  search: 'M7 2.5a4.5 4.5 0 1 0 0 9 4.5 4.5 0 0 0 0-9zm3.5 8 3.5 3.5',
  more: 'M3 8h.01M8 8h.01M13 8h.01',
  bin: 'M2.5 4h11M6 4V2.5h4V4M4 4l.7 9.5h6.6L12 4',
  keep: 'M3 2.5h8l2 2v9H3zM5 2.5v3.5h5V2.5M5 13.5V9h6v4.5',
  flag: 'M3.5 14V2.5h8l-1.5 3 1.5 3h-8',
};

function Marker({ children, className }: { children: React.ReactNode; className: string }) {
  return <span className={`absolute grid size-4 place-items-center rounded-full bg-[#f59e0b] text-[10px] font-bold text-ink ${className}`}>{children}</span>;
}

function BrowserWarning() {
  return (
    <div className={`${windows} ${frame}`}>
      <div className="flex items-center gap-2 bg-[#f3f3f3] px-2.5 py-2 text-muted">
        <span className="min-w-0 flex-1 truncate rounded-full bg-white px-3 py-1">pippo.sagnik.fun/download</span>
        <span className="relative grid size-6 place-items-center rounded bg-ink/10 text-ink">
          <Icon d={ICONS.download} />
          <span className="absolute -top-0.5 -right-0.5 size-2 rounded-full bg-[#f59e0b]" />
        </span>
        <Icon d={ICONS.more} />
      </div>

      <div className="flex items-center gap-3 px-3 py-2.5">
        <b className="mr-auto text-[14px] font-semibold">Downloads</b>
        <Icon d={ICONS.folder} />
        <Icon d={ICONS.search} />
        <Icon d={ICONS.more} />
      </div>

      <div className="mx-1.5 flex gap-2.5 rounded-md bg-ink/[.04] p-2">
        <svg viewBox="0 0 20 18" className="mt-0.5 h-5 w-6 shrink-0"><path d="M10 1l9.5 16H.5z" fill="#f7b500" /><path d="M10 7v5m0 2.2v.3" stroke="#111" strokeWidth="1.8" strokeLinecap="round" /></svg>
        <p className="min-w-0 flex-1">
          <b className="font-semibold">pippo-setup.exe</b> isn’t commonly downloaded. Make sure you trust pippo-setup.exe before you open it.
        </p>
        <span className="flex h-fit gap-1.5">
          <Icon d={ICONS.bin} />
          <span className="relative">
            <Marker className="-top-3.5 -left-3.5">1</Marker>
            <span className="block rounded bg-ink/10 outline-2 outline-offset-1 outline-[#f59e0b]"><Icon d={ICONS.more} /></span>
          </span>
        </span>
      </div>

      <div className="mt-1 mr-2 mb-3 ml-auto w-48 rounded-lg border border-ink/10 bg-white p-1 shadow-[0_12px_24px_-8px_rgb(0_0_0/.3)]">
        <p className="relative flex items-center gap-2.5 rounded bg-ink/[.06] px-2.5 py-1.5 outline-2 -outline-offset-2 outline-[#f59e0b]">
          <Marker className="top-1.5 -left-6">2</Marker>
          <Icon d={ICONS.keep} />Keep
          <Pointer />
        </p>
        <p className="flex items-center gap-2.5 px-2.5 py-1.5"><Icon d={ICONS.bin} />Delete</p>
        <p className="flex items-center gap-2.5 border-t border-ink/10 px-2.5 py-1.5"><Icon d={ICONS.flag} />Report this app as safe</p>
      </div>
    </div>
  );
}

function KeepAnyway() {
  return (
    <div className={`${windows} ${frame} p-4`}>
      <p className="text-[14px] leading-5 font-semibold">Make sure you trust pippo-setup.exe before you open it</p>
      <p className="mt-2 text-muted">Microsoft Defender SmartScreen couldn’t verify if this file is safe because it isn’t commonly downloaded.</p>
      <p className="mt-2">Publisher: Unknown</p>
      <p className="mt-3 text-[#0067c0]">Show less</p>
      <p className="mt-1"><Click className="text-[#0067c0]">Keep anyway</Click></p>
      <p className="mt-4 flex justify-end gap-2">
        <span className="rounded bg-[#0067c0] px-5 py-1 text-white">Delete</span>
        <span className="rounded border border-ink/20 px-4 py-1">Cancel</span>
      </p>
    </div>
  );
}

function SmartScreen({ open = false }: { open?: boolean }) {
  return (
    <div className={`${windows} overflow-hidden rounded-sm bg-[#0067c0] p-4 text-white shadow-[0_20px_34px_-22px_rgb(17_17_17/.6)]`}>
      <p className="text-right text-sm leading-none">✕</p>
      <p className="text-lg leading-6 font-light">Windows protected your PC</p>
      <p className="mt-2">Microsoft Defender SmartScreen prevented an unrecognized app from starting. Running this app might put your PC at risk.</p>
      {open ? (
        <p className="mt-3">App: pippo-setup.exe<br />Publisher: Unknown publisher</p>
      ) : (
        <p className="mt-2"><Click className="underline">More info</Click></p>
      )}
      <p className="mt-6 flex justify-end gap-2">
        {open && <Click className="bg-white/20 px-4 py-1.5">Run anyway</Click>}
        <span className="bg-white/20 px-4 py-1.5">Don’t run</span>
      </p>
    </div>
  );
}

function Installer() {
  return (
    <div className={`${windows} ${frame}`}>
      <div className="flex items-center justify-between px-3 py-2">
        <span className="flex items-center gap-2"><img src="/assets/pippo.svg" alt="" className="size-4" />Setup - pippo</span>
        <span className="text-muted">—&nbsp;&nbsp;✕</span>
      </div>
      <div className="px-4 pt-3 pb-6">
        <p className="text-[15px] leading-5 font-semibold">Select Additional Tasks</p>
        <p className="mt-1 text-muted">Which additional tasks should be performed?</p>
        <p className="mt-5">Additional shortcuts:</p>
        <p className="mt-2">
          <Click className="rounded-sm">
            <span className="flex items-center gap-2">
              <span className="tick grid size-3.5 place-items-center rounded-[3px] bg-[#0067c0] text-white"><svg viewBox="0 0 12 12" className="size-2.5" fill="none" stroke="currentColor" strokeWidth="2"><path d="m2 6.5 2.5 2.5L10 3.5" /></svg></span>
              Create a desktop shortcut
            </span>
          </Click>
        </p>
      </div>
      <div className="flex justify-end gap-2 border-t border-ink/10 bg-[#f3f3f3] px-3 py-2.5">
        <span className="rounded border border-[#0067c0] bg-white px-5 py-1">Next</span>
        <span className="rounded border border-ink/20 bg-white px-4 py-1">Cancel</span>
      </div>
    </div>
  );
}

function Step({ n, title, children, picture }: { n: number; title: string; children: React.ReactNode; picture: React.ReactNode }) {
  return (
    <li className="flex min-w-0 flex-col gap-6 bg-white p-7 lg:p-8">
      <div>
        <p aria-hidden="true" className="grid size-8 place-items-center rounded-full bg-ink text-sm font-medium text-white">{n}</p>
        <h2 className="mt-4 text-2xl font-medium tracking-tight">{title}</h2>
        <div className="mt-2 max-w-[46ch] space-y-3 text-base leading-6 text-muted">{children}</div>
      </div>
      <div aria-hidden="true" className="space-y-3">{picture}</div>
    </li>
  );
}

export function Install({ download }: { download: string }) {
  useEffect(() => {
    // The file is served as an attachment, so the page stays put while it downloads.
    const timer = window.setTimeout(() => window.location.assign(download), 800);
    return () => window.clearTimeout(timer);
  }, [download]);

  return (
    <section className="mx-auto max-w-[1200px] px-5 py-16 md:py-24">
      <h1 className="text-5xl leading-[1.02] tracking-[-0.04em] md:text-7xl">Install pippo</h1>
      <p className="mt-5 text-lg text-muted">
        Your download starts by itself. If it does not, <a href={download} className="text-ink underline">download pippo-setup.exe</a>.
      </p>

      <ol className="mt-12 grid gap-px overflow-hidden rounded-2xl border border-ink/10 bg-ink/10 md:grid-cols-3">
        <Step n={1} title="Keep the download" picture={<div className="sequence"><BrowserWarning /><KeepAnyway /></div>}>
          <p>Your browser may say the file is not safe to download. In Edge, open the <b className="text-ink">…</b> menu beside the file and choose <b className="text-ink">Keep</b>. If Edge asks again, choose <b className="text-ink">Show more</b>, then <b className="text-ink">Keep anyway</b>. In other browsers, choose <b className="text-ink">Keep</b>.</p>
        </Step>

        <Step n={2} title="Open it and run anyway" picture={<div className="sequence"><SmartScreen /><SmartScreen open /></div>}>
          <p>Open the file. Windows may warn about an unknown publisher because pippo is in beta and not yet code-signed. Choose <b className="text-ink">More info</b>, then <b className="text-ink">Run anyway</b>.</p>
          <p>Only do this for a file you got from this page or from pippo’s GitHub releases.</p>
        </Step>

        <Step n={3} title="Run the setup" picture={<Installer />}>
          <p>Tick <b className="text-ink">Create a desktop shortcut</b> if you want one, choose <b className="text-ink">Next</b>, then <b className="text-ink">Install</b>. It needs no administrator password.</p>
          <p>pippo then asks which languages you speak, downloads their models and checks your microphone. Hold Left Alt and talk.</p>
        </Step>
      </ol>
    </section>
  );
}
