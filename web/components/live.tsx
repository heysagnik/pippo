'use client';

import { useEffect, useRef } from 'react';

export function Live({ className, children }: { className: string; children: React.ReactNode }) {
  const ref = useRef<HTMLElement>(null);

  useEffect(() => {
    const card = ref.current;
    if (!card) return;
    const observer = new IntersectionObserver(([entry]) => card.toggleAttribute('data-live', entry.isIntersecting), { threshold: 0.5 });
    observer.observe(card);
    return () => observer.disconnect();
  }, []);

  return <article ref={ref} className={className}>{children}</article>;
}
