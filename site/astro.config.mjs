// @ts-check
import { execFileSync } from 'node:child_process';
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';

// Detent has no release tags yet, so the header pill names the commit the docs
// were built from instead of a version. Falls back to "dev" outside a git checkout.
function gitRevision() {
	try {
		return execFileSync('git', ['rev-parse', '--short=7', 'HEAD'], { encoding: 'utf8' }).trim();
	} catch {
		return 'dev';
	}
}
const REVISION = gitRevision();

import { docsMarkdown, kronuzDocs } from '@kronuz/starlight-core/lib/kronuzDocs.mjs';
import { sidebar } from './src/lib/sidebar.mjs';
import { SITE_TITLE, SITE_DESCRIPTION, REPO_URL } from './src/consts';

// Detent documentation, on Astro + Starlight with the Kronuz theme shared with the
// Xapiand docs and the blog. Search is Starlight's built-in Pagefind (local, static).
const BASE = '/Detent';

export default defineConfig({
	site: 'https://kronuz.com',
	base: BASE,
	vite: {
		server: {
			allowedHosts: true,
		},
	},
	// ANSI blocks, hints, D2 diagrams, and external links in a new tab.
	markdown: docsMarkdown,
	integrations: [
		starlight({
			title: SITE_TITLE,
			description: SITE_DESCRIPTION,
			logo: { src: './src/assets/logo.svg', alt: 'Detent' },
			favicon: '/favicon.svg',
			// The landing page uses the same typefaces as the Xapiand home (Lato body,
			// Montserrat display).
			head: [
				{ tag: 'link', attrs: { rel: 'icon', href: `${BASE}/favicon.ico`, sizes: '32x32' } },
				{ tag: 'link', attrs: { rel: 'apple-touch-icon', href: `${BASE}/apple-touch-icon.png` } },
				{ tag: 'link', attrs: { rel: 'apple-touch-icon', sizes: '152x152', href: `${BASE}/apple-touch-icon-152.png` } },
				{ tag: 'link', attrs: { rel: 'apple-touch-icon', sizes: '167x167', href: `${BASE}/apple-touch-icon-167.png` } },
				{ tag: 'link', attrs: { rel: 'manifest', href: `${BASE}/site.webmanifest` } },
				{ tag: 'link', attrs: { rel: 'preconnect', href: 'https://fonts.gstatic.com', crossorigin: true } },
				{
					tag: 'link',
					attrs: {
						rel: 'stylesheet',
						href: 'https://fonts.googleapis.com/css2?family=Lato:ital,wght@0,300;0,400;0,700;1,300;1,400;1,700&family=Montserrat:wght@800&display=swap',
					},
				},
			],
			editLink: {
				baseUrl: `${REPO_URL}/edit/main/site/`,
			},
			social: [{ icon: 'github', label: 'GitHub', href: REPO_URL }],
			sidebar,
			// The docs components, Markdown setup, and route middleware live in
			// @kronuz/starlight-core; the header pill names the commit, and the REST
			// examples' curl lines call a local server.
			plugins: kronuzDocs({
				discussions: { backend: 'https://comments.kronuz.com/kronuz' },
				footer: { license: { name: 'MIT License', href: `${BASE}/copyright/` } },
				header: {
					pill: {
						label: `main @ ${REVISION}`,
						title: `Detent main @ ${REVISION}`,
						href: REVISION === 'dev' ? REPO_URL : `${REPO_URL}/commit/${REVISION}`,
					},
					badge: { workflow: 'pages.yml', branch: 'main', title: 'Docs build status' },
				},
				restHost: 'http://localhost:8317',
			}),
		}),
	],
});
