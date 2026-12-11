import { defineRouteMiddleware } from '@astrojs/starlight/route-data';
import { readerPreferences } from '@kronuz/starlight-core/lib/readerPreferences.mjs';
import { REPO_URL } from './consts';

// Detent has no release tags yet: the header pill names the commit the docs were built from.
const revision = import.meta.env.PUBLIC_DETENT_REVISION;

// Lead the "On this page" list with the page title instead of Starlight's generic
// "Overview". Mutating route.toc here covers both the desktop right-sidebar TOC and the
// mobile "On this page" dropdown (both read route.toc), which replaces the two component
// overrides this used to require. Mirrors the blogs' src/starlightRouteData.ts.
export const onRequest = defineRouteMiddleware((context) => {
	(context.locals as typeof context.locals & { kzFooter?: unknown }).kzFooter = {
		copyrightHref: `${import.meta.env.BASE_URL.replace(/\/$/, '')}/copyright/`,
		statsNotice: true,
	};
	(context.locals as typeof context.locals & { kzHeader?: unknown }).kzHeader = {
		pill: {
			label: `main @ ${revision}`,
			title: `Detent main @ ${revision}`,
			href: revision === 'dev' ? REPO_URL : `${REPO_URL}/commit/${revision}`,
		},
		badge: { workflow: 'pages.yml', branch: 'main', title: 'Docs build status' },
	};
	context.locals.starlightRoute.head.push({ tag: 'script', content: readerPreferences });
	const route = context.locals.starlightRoute;
	const topItem = route?.toc?.items?.find((it) => it.slug === '_top');
	if (topItem && route.entry?.data?.title) topItem.text = route.entry.data.title;
});
