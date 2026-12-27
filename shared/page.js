// The buttons of the page that a program saves. Everything works without a
// connection, and nothing is sent anywhere.
const cloverPage = {
  icons: {
    save: "M12 3v12M7 10l5 5 5-5M4 15v5h16v-5",
    expand: "M15 4h5v5M9 20H4v-5M20 4l-6 6M4 20l6-6",
    reset: "M4 4v5h5M4 9a8.5 8.5 0 1 1-.4 5",
    close: "M6 6l12 12M18 6L6 18",
  },
  button(icon, label, press) {
    const button = document.createElement("button");
    button.className = "icon";
    button.title = label;
    button.setAttribute("aria-label", label);
    button.innerHTML =
      '<svg viewBox="0 0 24 24"><path d="' + this.icons[icon] + '"/></svg>';
    button.onclick = press;
    return button;
  },
  save(blob, name) {
    const link = document.createElement("a");
    link.download = name;
    link.href = URL.createObjectURL(blob);
    link.click();
    setTimeout(() => URL.revokeObjectURL(link.href), 60000);
  },
  // Adds the download button to the picture or sound just above the script.
  media(script, name, extension) {
    const figure = script.parentElement;
    const caption = figure.querySelector("figcaption");
    const title = caption.querySelector("span").textContent;
    const file = title.replace(/[^\p{L}\p{N} _-]+/gu, " ").trim() || name;
    const save = async () => {
      const source = figure.querySelector("img, audio").src;
      this.save(await (await fetch(source)).blob(), file + extension);
    };
    caption.append(this.button("save", "Download " + title, save));
    script.remove();
  },
};
