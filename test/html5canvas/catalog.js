// Shows the elements of the collections that svg2paint generated: each one drawn into a canvas,
// with its id and bounds
const catalog = {
    // Size of a canvas, and the margin around the element in it, in CSS pixels
    canvasSize: 200,
    margin: 16,

    create(parent, collections) {
        for (const [name, collection] of Object.entries(collections)) {
            const section = document.createElement('section');

            const heading = document.createElement('h2');
            const ids = Object.keys(collection.elements);
            heading.textContent = name;
            const count = document.createElement('span');
            count.className = 'count';
            count.textContent = ids.length === 1 ? '1 element' : ids.length + ' elements';
            heading.append(' ', count);

            const list = document.createElement('ul');
            for (const id of ids)
                list.appendChild(catalog.createItem(collection, id));

            section.append(heading, list);
            parent.appendChild(section);
        }
    },

    createItem(collection, id) {
        const size = catalog.canvasSize;
        const bounds = collection.elements[id].bounds;
        const scale = Math.min((size - 2 * catalog.margin) / bounds.width,
                               (size - 2 * catalog.margin) / bounds.height);
        const width = bounds.width * scale;
        const height = bounds.height * scale;

        // As many canvas pixels as device pixels, to be sharp on high-DPI screens
        const ratio = window.devicePixelRatio || 1;
        const canvas = document.createElement('canvas');
        canvas.width = size * ratio;
        canvas.height = size * ratio;
        canvas.style.width = canvas.style.height = size + 'px';
        const context = canvas.getContext('2d');
        context.scale(ratio, ratio);
        collection.draw(context, id, (size - width) / 2, (size - height) / 2, width, height);

        const name = document.createElement('div');
        name.className = 'id';
        name.textContent = id;
        const details = document.createElement('div');
        details.className = 'bounds';
        details.textContent = bounds.width.toFixed(1) + ' × ' + bounds.height.toFixed(1)
            + ' at ' + bounds.x.toFixed(1) + ', ' + bounds.y.toFixed(1);
        const caption = document.createElement('figcaption');
        caption.append(name, details);

        const figure = document.createElement('figure');
        figure.append(canvas, caption);
        const item = document.createElement('li');
        item.appendChild(figure);
        return item;
    },
};
