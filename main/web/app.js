(() => {
  'use strict';

  const form = document.getElementById('add-form');
  const input = document.getElementById('name-input');
  const list = document.getElementById('user-list');
  const empty = document.getElementById('empty');
  const statusEl = document.getElementById('status');

  function setStatus(message, type) {
    statusEl.textContent = message || '';
    statusEl.className = 'status' + (type ? ' ' + type : '');
  }

  // Wrapper around fetch: JSON in/out, readable errors from the server.
  async function api(path, options = {}) {
    const init = { cache: 'no-store', ...options };
    if (init.body !== undefined) {
      init.method = 'POST';
      init.headers = { 'Content-Type': 'application/json' };
      init.body = JSON.stringify(init.body);
    }

    const res = await fetch(path, init);
    const text = await res.text();

    if (!res.ok) {
      // httpd_resp_send_err replies with a short plain/HTML message.
      const msg = text.replace(/<[^>]*>/g, '').trim();
      throw new Error(msg || `Request failed (${res.status})`);
    }
    return text ? JSON.parse(text) : {};
  }

  function render(users) {
    list.replaceChildren();

    const ids = Object.keys(users).sort((a, b) => Number(a) - Number(b));
    empty.hidden = ids.length > 0;

    for (const id of ids) {
      const li = document.createElement('li');

      const idEl = document.createElement('span');
      idEl.className = 'id';
      idEl.textContent = '#' + id;

      const nameEl = document.createElement('span');
      nameEl.className = 'name';
      nameEl.textContent = users[id].name; // textContent: never parsed as HTML

      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'remove';
      btn.textContent = 'Remove';
      btn.addEventListener('click', () => removeUser(id, users[id].name, btn));

      li.append(idEl, nameEl, btn);
      list.append(li);
    }
  }

  async function loadUsers() {
    try {
      render(await api('/api/users'));
    } catch (err) {
      setStatus('Could not load users: ' + err.message, 'error');
    }
  }

  async function addUser(name) {
    const submit = form.querySelector('button');
    submit.disabled = true;
    try {
      await api('/api/users/add', { body: { name } });
      input.value = '';
      setStatus(`Added "${name}".`, 'ok');
      await loadUsers();
    } catch (err) {
      setStatus('Could not add user: ' + err.message, 'error');
    } finally {
      submit.disabled = false;
      input.focus();
    }
  }

  async function removeUser(id, name, btn) {
    if (!confirm(`Remove "${name}"?`)) return;
    btn.disabled = true;
    try {
      await api('/api/users/remove', { body: { id } });
      setStatus(`Removed "${name}".`, 'ok');
      await loadUsers();
    } catch (err) {
      btn.disabled = false;
      setStatus('Could not remove user: ' + err.message, 'error');
    }
  }

  form.addEventListener('submit', (event) => {
    event.preventDefault();
    const name = input.value.trim();
    if (name) addUser(name);
  });

  loadUsers();
})();
