'use client';

import { useEffect } from 'react';

declare global {
  interface Window {
    trackEvent?: (name: string, data?: Record<string, string>) => void;
  }
}

/** The tracker loads async, so an event fired early waits up to five seconds for it. */
export function track(name: string, data: Record<string, string>, tries = 20) {
  if (window.trackEvent) window.trackEvent(name, data);
  else if (tries) window.setTimeout(() => track(name, data, tries - 1), 250);
}

/** Sends the event named by the clicked element's data-event and data-from. */
export function Analytics() {
  useEffect(() => {
    const click = (e: MouseEvent) => {
      const target = (e.target as Element).closest<HTMLElement>('[data-event]');
      if (target?.dataset.event) track(target.dataset.event, { from: target.dataset.from ?? '' });
    };
    document.addEventListener('click', click);
    return () => document.removeEventListener('click', click);
  }, []);

  return null;
}
