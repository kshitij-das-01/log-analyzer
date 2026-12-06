import React from 'react';

export interface PaginationControlsProps {
  totalPages: number;
  currentPage: number;
  onPageChange: (page: number) => void;
}

export const PaginationControls: React.FC<PaginationControlsProps> = ({ totalPages, currentPage, onPageChange }) => {
  const [page, setPage] = React.useState(currentPage);

  const handlePageChange = (event: React.ChangeEvent<HTMLInputElement>) => {
    const value = event.target.valueAsNumber;
    if (value >= 1 && value <= totalPages) {
      setPage(value);
      onPageChange(value);
    }
  };

  return (
    <nav aria-label="Page navigation" className="flex justify-between items-center">
      <div className="flex items-center">
        <span className="text-sm text-gray-500">
          Page {page} of {totalPages}
        </span>
      </div>
      <div className="flex items-center">
        {page > 1 && (
          <button
            type="button"
            className="rounded-md bg-white px-3 py-1 text-sm font-medium text-gray-500 shadow-sm hover:bg-gray-100"
            onClick={() => onPageChange(page - 1)}
          >
            Previous
          </button>
        )}
        {page < totalPages && (
          <button
            type="button"
            className="rounded-md bg-white px-3 py-1 text-sm font-medium text-gray-500 shadow-sm hover:bg-gray-100"
            onClick={() => onPageChange(page + 1)}
          >
            Next
          </button>
        )}
        <input
          type="number"
          value={page}
          min={1}
          max={totalPages}
          className="mx-2 rounded-md border w-16 py-1.5 text-center text-sm font-medium text-gray-500 placeholder-gray-400 focus:ring-2 focus:ring-primary-500 focus:border-primary-500"
          onChange={handlePageChange}
        />
      </div>
    </nav>
  );
};
