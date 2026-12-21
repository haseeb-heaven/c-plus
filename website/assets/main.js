/* C+ website behavior: theme toggle, scroll UI, mobile nav, reveal animations, copy buttons. */
(function () {
  'use strict';

  // ---------- Theme (light / dark) ----------
  var themeButtons = Array.prototype.slice.call(document.querySelectorAll('[data-theme-toggle]'));

  function currentTheme() {
    return document.documentElement.getAttribute('data-theme') === 'light' ? 'light' : 'dark';
  }

  function applyTheme(theme, persist) {
    document.documentElement.setAttribute('data-theme', theme);

    var meta = document.querySelector('meta[name="theme-color"]');
    if (meta) {
      meta.setAttribute('content', theme === 'light' ? '#f6f9f7' : '#0a0a0a');
    }

    var label = theme === 'light' ? 'Switch to dark mode' : 'Switch to light mode';
    themeButtons.forEach(function (button) {
      button.setAttribute('aria-label', label);
      button.setAttribute('title', label);
    });

    if (persist) {
      try {
        localStorage.setItem('cplus-theme', theme);
      } catch (error) {
        /* Storage can be blocked; the toggle still works for this page. */
      }
    }
  }

  applyTheme(currentTheme(), false);

  themeButtons.forEach(function (button) {
    button.addEventListener('click', function () {
      applyTheme(currentTheme() === 'light' ? 'dark' : 'light', true);
    });
  });

  // ---------- Dynamic scroll UI ----------
  var progressBar = document.querySelector('.scroll-progress');
  var header = document.querySelector('.site-header');

  function onScroll() {
    if (progressBar) {
      var doc = document.documentElement;
      var max = doc.scrollHeight - window.innerHeight;
      var ratio = max > 0 ? doc.scrollTop / max : 0;
      var clamped = Math.min(1, Math.max(0, ratio));
      progressBar.style.transform = 'scaleX(' + clamped.toFixed(4) + ')';
    }

    if (header) {
      header.classList.toggle('is-scrolled', window.scrollY > 8);
    }
  }

  window.addEventListener('scroll', onScroll, { passive: true });
  window.addEventListener('resize', onScroll);
  onScroll();

  // ---------- Dynamic footer year ----------
  Array.prototype.forEach.call(document.querySelectorAll('[data-year]'), function (el) {
    el.textContent = String(new Date().getFullYear());
  });

  // Mobile navigation toggle.
  var toggle = document.querySelector('.nav-toggle');
  var nav = document.getElementById('site-nav');

  if (toggle && nav) {
    toggle.addEventListener('click', function () {
      var open = nav.classList.toggle('is-open');
      toggle.setAttribute('aria-expanded', open ? 'true' : 'false');
    });

    nav.addEventListener('click', function (event) {
      if (event.target && event.target.tagName === 'A') {
        nav.classList.remove('is-open');
        toggle.setAttribute('aria-expanded', 'false');
      }
    });

    document.addEventListener('keydown', function (event) {
      if (event.key === 'Escape' && nav.classList.contains('is-open')) {
        nav.classList.remove('is-open');
        toggle.setAttribute('aria-expanded', 'false');
        toggle.focus();
      }
    });
  }

  // Reveal feature cards as they enter the viewport.
  var revealItems = Array.prototype.slice.call(document.querySelectorAll('[data-reveal]'));

  if (revealItems.length && 'IntersectionObserver' in window) {
    document.body.classList.add('reveal-ready');

    var observer = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) {
          var el = entry.target;
          var delay = Number(el.getAttribute('data-reveal-delay') || 0);
          window.setTimeout(function () {
            el.classList.add('is-visible');
          }, delay);
          observer.unobserve(el);
        }
      });
    }, { threshold: 0.15, rootMargin: '0px 0px -40px 0px' });

    revealItems.forEach(function (item) {
      observer.observe(item);
    });
  }

  // Copy buttons for static code samples.
  function copyText(text) {
    if (navigator.clipboard && navigator.clipboard.writeText) {
      return navigator.clipboard.writeText(text);
    }

    return new Promise(function (resolve, reject) {
      var area = document.createElement('textarea');
      area.value = text;
      area.setAttribute('readonly', '');
      area.style.position = 'fixed';
      area.style.opacity = '0';
      document.body.appendChild(area);
      area.select();

      try {
        document.execCommand('copy');
        resolve();
      } catch (error) {
        reject(error);
      } finally {
        document.body.removeChild(area);
      }
    });
  }

  Array.prototype.forEach.call(document.querySelectorAll('[data-copy-target]'), function (button) {
    button.addEventListener('click', function () {
      var target = document.querySelector(button.getAttribute('data-copy-target'));
      if (!target) {
        return;
      }

      var original = button.textContent;
      copyText(target.textContent).then(function () {
        button.textContent = 'Copied';
        window.setTimeout(function () {
          button.textContent = original;
        }, 1600);
      }).catch(function () {
        button.textContent = 'Copy failed';
        window.setTimeout(function () {
          button.textContent = original;
        }, 1600);
      });
    });
  });
})();
