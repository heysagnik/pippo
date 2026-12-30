import { Bento } from '@/components/bento';
import { Footer } from '@/components/footer';
import { Hero } from '@/components/hero';
import { Nav } from '@/components/nav';

const REPO = 'https://github.com/heysagnik/pippo';
const RELEASES = `${REPO}/releases`;

export default function Home() {
  return (
    <>
      <a href="#main" className="sr-only z-30 rounded-lg bg-accent px-4 py-2 text-white focus:not-sr-only focus:fixed focus:top-3 focus:left-3">
        Skip to content
      </a>
      <Nav download={RELEASES} repo={REPO} />

      <main id="main">
        <Hero download={RELEASES} repo={REPO} />
        <Bento />
      </main>

      <Footer download={RELEASES} repo={REPO} />
    </>
  );
}
