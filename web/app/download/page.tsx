import type { Metadata } from 'next';
import { Footer } from '@/components/footer';
import { Install } from '@/components/install';
import { DOWNLOAD, REPO } from '../site';

export const metadata: Metadata = {
  title: 'Download pippo for Windows',
  description: 'Download pippo and install it in three steps, including what to do if Windows warns about an unknown publisher.',
  alternates: { canonical: '/download' },
};

export default function Download() {
  return (
    <>
      <header className="mx-auto flex max-w-[1200px] px-5 pt-4">
        <a href="/" aria-label="pippo home" className="flex min-h-11 items-center gap-2">
          <img src="/assets/pippo.svg" alt="" width={32} height={32} />
          <img src="/assets/wordmark-light.svg" alt="" width={58} height={24} />
        </a>
      </header>
      <main>
        <Install download={DOWNLOAD} />
      </main>
      <Footer repo={REPO} />
    </>
  );
}
